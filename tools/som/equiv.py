#!/usr/bin/env python3
"""equiv.py: certifies the C by running it against the original.

Every routine's original code (in a 65816 interpreter over the user's ROM)
and its C start from the same made-up states and must leave the same work
RAM, cartridge RAM, hardware writes in order, and registers a caller reads.
See tools/som/equiv/host.c. States are made until every instruction of the
routine has run and at least 48 of them agree, or the cases run out.

    equiv.py [us|jp] [NAME ...]    certify (all, or the named routines)
        --linked                   the C calls the C, not the original
        --partial                  leave out files that do not compile yet
        --cases N                  most states per routine (default 1500)
        --plant N                  break N routines on purpose, one change in
                                   each, and count how many are caught
Writes build/som/equiv.json when run over every routine.
"""
import collections, concurrent.futures, fcntl, hashlib, json, os, random, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import analysis, final, gen, names, program, rom as R  # noqa: E402
from isa65816 import OPS, length  # noqa: E402

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'equiv')
OUT = os.path.join(R.BUILD, 'equiv')
# Two runs at once need folders of their own: EQUIV_TAG names one.
TAG = '_' + os.environ['EQUIV_TAG'] if os.environ.get('EQUIV_TAG') else ''
JOBS = max(2, min(int(os.environ.get('EQUIV_JOBS', 8)), (os.cpu_count() or 4) - 2))
STACKED = '0123456789EFGHIJKLMNOPQRSTU'      # a stack byte's letter, by its distance


def cpu(o):
    """Where the code at an image offset runs."""
    return 0x0B00 if o == 0x9A60 else R.run(o)


def letters(sig, half=()):
    """half: registers of which only the high byte is read."""
    out = ''
    for n, t in sig:
        if n in 'axy' and len(n) == 1:
            out += {'a': 'h', 'x': 'i', 'y': 'j'}[n] if n.upper() in half else n.upper() if t == 'u16' else n
        elif n in ('c', 'z', 'n', 'v'):
            out += n
        elif n == 'drop':
            out += 'D'
        elif n.startswith('stack'):
            out += ''.join(STACKED[int(n[5:]) + i] for i in range(2 if t == 'u16' else 1))
    return out


def field(n, t, r):
    """A parameter's or result's place in the register file r."""
    if n.startswith('stack'):
        k = int(n[5:])
        return '%sunder[%d]' % (r, k) if t == 'u8' else 'W(%sunder[%d], %sunder[%d])' % (r, k + 1, r, k)
    return r + n


def put(n, t, r, v):
    if n.startswith('stack'):
        k = int(n[5:])
        return '%sunder[%d] = LO(%s);' % (r, k, v) + (' %sunder[%d] = HI(%s);' % (r, k + 1, v) if t == 'u16' else '')
    return '%s%s = %s;' % (r, n, v)


def call_fields(ins, var):
    """Arguments of the C from a register file, and the other way round."""
    args, k = [], 0
    for n, t in ins:
        if re.fullmatch(r's\d+', n):
            args.append('(%s)%s->s[%d]' % (t, var, k)); k += 1
        elif t == 'bool':
            args.append('%s->%s' % (var, n))
        else:
            args.append('(%s)%s' % (t, field(n, t, var + '->')))
    return ', '.join(args)


class Side:
    def __init__(self, P, ver, plant=None):
        self.P, self.ver = P, ver
        self.c = P.us if ver == 'us' else P.jp
        self.ups = {}
        self.dir = os.path.join(OUT, ver + ('_plant' if plant else '') + TAG)
        os.makedirs(os.path.join(self.dir, 'src'), exist_ok=True)
        self.ids = []           # (identifier, entry); then the other widths
        self.width = {}
        for e, q in P.order:
            a = e if ver == 'us' else q
            if a is not None and P.rid(e, q) not in P.parts:
                self.ids.append((P.rid(e, q), a))
        for k, (b, w, e, q) in P.forms.items():
            a = e if ver == 'us' else q
            if a is not None:
                self.ids.append((k, a))
                self.width[k] = w
        self.num = {k: i for i, (k, _) in enumerate(self.ids)}
        self.planted, self.left = {}, None
        self.plant = plant or []

    # ---- the C, each definition renamed so that a call can be routed ----
    def sources(self):
        idents = set(self.num)
        self.have, self.src, self.where = set(), [], {}
        for d, _, fs in os.walk(gen.SRC):
            if '/sound/driver' in d or d.endswith('/include'):
                continue
            for f in sorted(fs):
                if not f.endswith('.c'):
                    continue
                p = os.path.join(d, f)
                t = final.back(open(p).read())

                def ren(m):
                    if m.group(2) not in idents:
                        return m.group(0)
                    self.have.add(m.group(2))
                    return m.group(1) + 'def_' + m.group(2) + m.group(3)
                t2 = re.sub(r'^((?:struct\s+)?[A-Za-z_]\w*\s+)(\w+)(\s*\([^;{}]*\)\s*\{)', ren, t, flags=re.M)
                for k in self.plant:
                    if 'def_%s(' % k in t2:
                        t2 = self.break_one(t2, k)
                q = os.path.join(self.dir, 'src', os.path.relpath(p, gen.SRC).replace('/', '__'))
                gen.put(q, '#line 1 "%s"\n' % p + t2)
                self.src.append(q)
                self.where[q] = set(re.findall(r'\bdef_(\w+)(?=\s*\([^;{}]*\)\s*\{)', t2))

    def break_one(self, t, k):
        """One small wrong thing in one routine's body."""
        i = t.index('def_%s(' % k)
        a = t.index('{', i)
        d, b = 1, a + 1
        while d:
            d += {'{': 1, '}': -1}.get(t[b], 0)
            b += 1
        body = t[a:b]
        code = re.sub(r'/\*.*?\*/', lambda m: ' ' * len(m.group(0)), body, flags=re.S)
        # not in what only the other version compiles
        blank = lambda s: re.sub(r'[^\n]', ' ', s)
        jp = self.ver == 'jp'
        code = re.sub(r'(\bVER\()([^(),]*)(,)([^(),]*)(?=\))',
                      lambda m: m[1] + (blank(m[2]) + m[3] + m[4] if jp else m[2] + m[3] + blank(m[4])), code)
        lines, on = code.split('\n'), [True]
        for i, l in enumerate(lines):
            if l.startswith('#if'):
                on.append(('!JP' in l) != jp)
            elif l.startswith('#else'):
                on[-1] = not on[-1]
            elif l.startswith('#endif'):
                on.pop()
            elif not all(on):
                lines[i] = blank(l)
        code = '\n'.join(lines)
        spots = []
        for m in re.finditer(r'(?<![\w.])(0x[0-9A-F]+|\d+)(?=[,;) ])', code):
            v = int(m.group(1), 0)
            spots.append((m.start(1), m.end(1), '0x%X' % (v ^ 1), 'number'))
        for x, y in (('==', '!='), ('!=', '=='), (' + ', ' - '), (' < ', ' <= '), (' >= ', ' > '), (' | ', ' & '), (' & ', ' | ')):
            for m in re.finditer(re.escape(x), code):
                spots.append((m.start(), m.end(), y, x.strip() + ' to ' + y.strip()))
        for m in re.finditer(r'(?<=\n)\s+wr(?:8|16)\([^;\n]*\);', code):
            spots.append((m.start(), m.end(), '', 'a write left out'))
        if not spots:
            return t
        s, e, new, what = random.Random(k).choice(spots)
        self.planted[k] = what + ' at line %d' % (t[:a + s].count('\n') + 1)
        return t[:a] + body[:s] + new + body[e:] + t[b:]

    # ---- the table of routines, the calls and the jump tables ----
    def facts(self):
        P, c, ver = self.P, self.c, self.ver
        o = ['#include "host.h"', '#include "routines.h"', '']
        for k, a in self.ids:
            if k in self.have:
                o.append(P.proto(k).replace(k + '(', 'def_' + k + '(') + ';')
        rows, wraps = [], []
        for k, a in self.ids:
            ins, outs = P.sig[k]
            n = self.num[k]
            fr = P.frame[ver, a]
            ret = P.ret_type(outs)
            pars = ', '.join('%s %s' % (t, x) for x, t in ins) or 'void'
            # a call from the C
            b = ['%s %s(%s)' % (ret, k, pars), '{']
            args = ', '.join(x for x, _ in ins)
            if k in self.have:
                b.append('    if (linked) %s%s;' % ('return ' if outs else '{ ', 'def_%s(%s)' % (k, args)) if outs else '    if (linked) { def_%s(%s); return; }' % (k, args))
            b.append('    Regs r; poison(&r);')
            j = 0
            for x, t in ins:
                if re.fullmatch(r's\d+', x):
                    b.append('    r.s[%d] = %s;' % (j, x)); j += 1
                else:
                    b.append('    ' + put(x, t, 'r.', x))
            b.append('    call_asm(%d, &r);' % n)
            if len(outs) == 1:
                b.append('    return (%s)%s;' % (outs[0][1], field(*outs[0], 'r.')))
            elif outs:
                b.append('    return (%s){ %s };' % (ret, ', '.join('(%s)%s' % (t, field(x, t, 'r.')) for x, t in outs)))
            b.append('}')
            wraps.append('\n'.join(b))
            if k in self.have:
                call = 'def_%s(%s)' % (k, call_fields(ins, 'r'))
                b = ['static void run_%s(Regs *r)' % k, '{']
                if not ins:
                    b.append('    (void)r;')
                if not outs:
                    b.append('    %s;' % call)
                elif len(outs) == 1:
                    b.append('    { %s v = %s; %s }' % (outs[0][1], call, put(*outs[0], 'r->', 'v')))
                else:
                    b.append('    %s v = %s;' % (ret, call))
                    b += ['    ' + put(x, t, 'r->', 'v.' + x) for x, t in outs]
                b.append('}')
                wraps.append('\n'.join(b))
            rows.append(self.row(k, a, ins, outs, fr))
        o += wraps
        tabs = []
        for t, (k, d) in enumerate(sorted(z for z in P.disp.items() if z[1][ver])):
            mem = d[ver]
            tabs.append((k, d))
            if d['at'][ver] in c.indirect:
                ms = [0x10000 | p for p, _ in mem]
                ms = [cpu(q) for _, q in mem]
            else:
                ms = [cpu(q) if q is not None else 0 for _, q in mem]
            o.append('static const u32 members_%d[] = { %s };' % (t, ', '.join('0x%06X' % m for m in ms)))
            if any((d['at'][ver], q) in c.mute for _, q in mem):
                bits = lambda k: bool(k & program.analysis.A) | bool(k & program.analysis.C) << 1
                o.append('static const u8 mute_%d[] = { %s };' % (t, ', '.join(str(bits(c.mute.get((d['at'][ver], q), 0))) for _, q in mem)))
                o.append('static const Wish wish_%d[] = { %s };' % (t, ', '.join('{ 0x%04X, %d }' % (s + c.ins[s][0] - 1 & 0xFFFF, bits(c.after[s])) for s in sorted(c.callers.get(c.own[d['at'][ver]], ())))))
            ins, outs = d['sig']
            ret = P.ret_type(outs)
            b = ['%s %s(%s)' % (ret, k, ', '.join('%s %s' % (ty, x) for x, ty in ins)), '{']
            b += ['    (void)%s;' % x for x, _ in ins[1:]]
            b.append('    switch (pick(%d, %s)) {' % (t, ins[0][0]))
            have = dict(ins[1:])
            ident = P.ident if ver == 'us' else P.ident_jp
            for i, (_, q) in enumerate(mem):
                if q is None:
                    continue
                m = ident(q)
                mi, mo = P.sig[m]
                args = ', '.join('(%s)%s' % (ty, x) if x in have else '0' for x, ty in mi)
                call = '%s(%s)' % (m, args)
                if not outs:
                    b.append('    case %d: %s; return;' % (i, call if not mo else '(void)' + call))
                    continue
                mo_d = dict(mo)
                f = []
                for x, ty in outs:
                    src = ('m' if len(mo) == 1 else 'm.' + x) if x in mo_d else x if x in have else '0'
                    if x in mo_d and ty == 'u16' and mo_d[x] == 'u8' and x in have:
                        src = 'W(HI(%s), %s)' % (x, src)
                    f.append('(%s)(%s)' % (ty, src))
                r = f[0] if len(outs) == 1 else '(%s){ %s }' % (ret, ', '.join(f))
                b.append('    case %d: { %s%s; return %s; }' % (i, '%s m = ' % P.ret_type(mo) if mo and any(x in mo_d for x, _ in outs) else '(void)' if mo else '', call, r))
            b.append('    }')
            b.append('    __builtin_unreachable();')
            b.append('}')
            o.append('\n'.join(b))
        o.append('const Table tables[] = {')
        for t, (k, d) in enumerate(tabs):
            at = d['at'][ver]
            mute = any((at, q) in c.mute for _, q in d[ver])
            o.append('    { 0x%06X, members_%d, %d, %s, %s, %s, %d },  /* %s */' % (
                cpu(at), t, len(d[ver]), 'true' if at in c.indirect else 'false', 'mute_%d' % t if mute else '0', 'wish_%d' % t if mute else '0', len(c.callers.get(c.own[at], ())) if mute else 0, k))
        o.append('};\nconst u32 ntables = %d;' % len(tabs))
        data, table = [], []
        for i, (decl, row) in enumerate(rows):
            data.append(decl)
            table.append('    ' + row + ',')
        o += data + ['const Routine routines[] = {'] + table + ['};', 'const u32 nroutines = %d;' % len(rows), '']
        gen.put(os.path.join(self.dir, 'facts.c'), '\n'.join(o))

    def width_of(self, k):
        return self.P.forms[k][0] if k in self.P.forms else k

    def bank(self, a):
        c = self.c
        dbs = {b for b in c.db.get(a, ()) if b is not None} or {0}
        if not hasattr(self, 'reached'):       # by a jump table or a pointer
            self.reached = {q for d in self.P.disp.values() for _, q in d[self.ver] or ()}
        gone = lambda e: not c.callers.get(e) and not c.jumps.get(e) and e not in self.reached
        dead = gone(a)
        if dead and dbs == {0x7E} and any(c.db.get(t) == {0x7E} and not gone(t) for o in c.body[a] for t in list(c.call.get(o, ())) + list(c.succ[o]) if t in c.body and t != a):
            return 0x7E             # what it goes on in runs with that bank
        if len(dbs) == 1 and not (dead and dbs == {0x7E}):
            return min(dbs)
        # It runs with several: 0 if it, or what it calls or jumps to with the
        # bank it was given, reaches a register by it.
        seen, work = set(), [a]
        while work:
            e = work.pop()
            if e in seen:
                continue
            seen.add(e)
            for o in c.body[e]:
                if len({b for b in c.db.get(o, ()) if b is not None}) < 2 and not dead:
                    continue
                mn, mode, v, *_ = c.text(o)
                if mode in ('abs', 'absx', 'absy') and mn not in ('jsr', 'jmp', 'pea') and v >= 0x2000 and (self.P.full(c, o) or 0) < 0x10000:
                    return 0
                work += [t for t in list(c.call.get(o, ())) + list(c.succ[o]) if t in c.body]
        return max(b for b in dbs if b in (0x7E, 0x7F)) if dbs & {0x7E, 0x7F} else max(dbs)

    def read(self, k, a, ins, half):
        """The registers it uses whatever its caller wants back. What only goes
        into a result is told from the result."""
        A, out = program.analysis, ''
        bare = self.c.bare.get(a, -1)
        for ch, (n, _) in zip(letters(ins, half), ins):
            if n in 'axy':
                lo, hi = {'a': (A.AL, A.AH), 'x': (A.XL, A.XH), 'y': (A.YL, A.YH)}[n]
                lo, hi = bare & lo and ch not in 'hij', bare & hi and ch not in 'axy'
                out += n.upper() if lo and hi else n if lo else {'a': 'h', 'x': 'i', 'y': 'j'}[n] if hi else ''
            else:
                out += ch
        return out

    def standing(self, k, a, m, x, ins, outs, fr, nunder, size):
        """Whether a stand-in can take the routine's place, and how it comes back."""
        c = self.c
        if self.left is None:
            self.left = {}
            for o, ts in c.call.items():
                n = o + c.ins[o][0]
                if n in c.db:
                    for t in ts:
                        for i, w in ((0, c.db), (1, c.dp)):
                            v = {b for b in w.get(n, ()) if b is not None}
                            if v != {b for b in w.get(o, ()) if b is not None}:
                                self.left.setdefault(t, (set(), set()))[i].update(v or {None})
        db, d = self.left.get(a, ((), ()))
        plain = not fr['pulls'] and not fr['drop'] and not nunder and size != 4 and not any(re.match(r's(tack)?\d', n) for n, _ in ins + outs)
        back, called = [], [w for w in ((0, 0), (0, 1), (1, 0), (1, 1)) if (a, *w) in c.map.exits]
        for w in ((0, 0), (0, 1), (1, 0), (1, 1)):
            ex = c.map.exits.get((a, *w))
            # only ever jumped to: what it returns with is its jumper's own
            back.append((w[0] << 1 | w[1]) if not called else 9 if ex is None or len(ex) > 1 else (w[0] << 1 | w[1]) if not ex else next(iter(ex))[0] << 1 | next(iter(ex))[1])
        if not plain or min(back) > 3:
            return 0, '{ 9, 9, 9, 9 }', -1, -1
        one = lambda s: next(iter(s)) if len(s) == 1 and None not in s else -1
        ends = any(c.map.exits[(a, *w)] for w in called) if called else fr['end'] != 'none'
        return 1 if ends else 2, '{ %s }' % ', '.join(map(str, back)), one(db), one(d)

    def row(self, k, a, ins, outs, fr):
        c, n = self.c, self.num[k]
        body = c.body[a]
        addrs, imms = set(), set()
        for o in body:
            mn, mode, v, ln, m, x = c.text(o)
            if mode in ('imm', 'immm', 'immx') and mn not in ('rep', 'sep'):
                imms |= {v & 255, v >> 8} if ln == 3 else {v & 255}
            elif mn not in ('jsr', 'jmp', 'jsl', 'jml', 'pea') and mode not in ('rel', 'rell', 'blk', 'imp', 'acc', 'sr', 'sriy'):
                f = self.P.full(c, o)
                if f and 0x7E0000 <= f < 0x800000:
                    addrs |= {f, f + 1}
        pulls = []
        for p in fr['pulls']:
            _, m, x = c.ins[p['next']]
            nx = p['next']
            if p['op'] == 'plp':
                kind, v = 'PULL_P', m << 5 | x << 4
            elif p['op'] == 'plb':
                kind, v = 'PULL_DB', max([b for b in c.db.get(nx, ()) if b is not None] or [0x7E])
            elif p['op'] == 'pld':
                kind, v = 'PULL_D', min([d for d in c.dp.get(nx, ()) if d < 0x100000] or [0])
            else:
                kind, v = ('PULL_PARAM', [n_ for n_, _ in ins if re.fullmatch(r's\d+', n_)].index(p['param'])) if p['param'] else ('PULL_JUNK', 0x5A)
            pulls.append('{ %s, %d, 0x%X }' % (kind, p['size'], v))
        un = self.P.under.get((self.ver, a), ({}, {}))
        deep = max([d + s - 1 for t in un for d, s in t.items()] or [0])
        assert not deep or not pulls, k
        _, m, x = c.ins[a]
        m, x = self.width.get(k, (m, x))
        size = {'rts': 2, 'rtl': 3, 'rti': 4}.get(fr['end'], fr['inner'])
        nunder = max(0, deep - fr['inner'] - (size if fr['drop'] else 0))
        assert deep < len(STACKED), k
        # the direct page: its own, a place in its caller's frame, or one of several
        pages = sorted(c.dp.get(a, ()) or {0})
        if any(n_ == 'dp' for n_, _ in ins):
            dps = [d for d in c.pages(a) if d < 0x100000] or [0x0200, 0x1600]
        else:
            dps = []
        d = next((d for d in pages if analysis.distance(d) is not None and d != analysis.FRAME), None) if a in c.heir else None
        if d is None:
            d = min([d for d in pages if d < 0x100000] or [0])
        more = [o for z, of in self.P.parts.items() if of == k for o in c.body[self.P.by_id[z][self.ver == 'jp']]]
        body = body + more
        decl = 'static const u32 body_%d[] = { %s };' % (n, ', '.join(map(str, body)))
        decl += '\nstatic const u16 dps_%d[] = { %s };' % (n, ', '.join(map(str, sorted(dps))) or '0')
        dbs = self.P.banks.get(self.width_of(k), [])
        decl += '\nstatic const u8 dbs_%d[] = { %s };' % (n, ', '.join(map(str, dbs)) or '0')
        decl += '\nstatic const u32 addrs_%d[] = { %s };' % (n, ', '.join(map(str, sorted(addrs))) or '0')
        decl += '\nstatic const u8 imms_%d[] = { %s };' % (n, ', '.join(map(str, sorted(imms))) or '0')
        hin, _ = self.P.halves(k)
        A = program.analysis        # what is wanted of it in this version
        live = c.forms[a, self.width[k]]['live'] if k in self.width else c.liveout[a]
        for r in A.rows('leftover.csv'):
            if k == 'fn_' + r['routine']:
                live &= ~sum({'A': A.A, 'X': A.X, 'Y': A.Y, 'y': A.YH}[z] for z in r['registers'])
        gone = 0
        if k in {'fn_' + r['routine'] for r in A.rows('drop_results.csv')}:     # one set when it returns, another when it goes past its caller
            for o in c.callers[a]:
                gone |= c.liveout[c.own[o]] & live
            live = sum({c.after[o] & live for o in c.callers[a]})
        given = dict(outs)
        hout = [z for lo, hi, z in ((A.AL, A.AH, 'A'), (A.XL, A.XH, 'X'), (A.YL, A.YH, 'Y')) if live & hi and not live & lo]
        outs = [(z, 'u8' if given[z] == 'u8' else ty) for z, ty in A.shape(live) if z in given] + [z for z in outs if z[0] not in ('a', 'x', 'y', 'c', 'z', 'n', 'v')]
        back_at = (lambda s: s + c.ins[s][0] - 1 & 0xFFFF)(next(iter(c.callers[a]))) if fr['drop'] and len(c.callers.get(a, ())) == 1 else 0
        return decl, '{ "%s", 0x%06X, %d, %d, %d, 0x%X, 0x%02X, %d, %d, %d, %d, %d, { %s }, %s, "%s", "%s", body_%d, %d, %d, addrs_%d, %d, imms_%d, %d, %d, %s, %d, %d, "%s", dps_%d, %d, dbs_%d, %d, 0x%04X, "%s", %d, %d }' % (
            k, cpu(a), sum(c.ins[o][0] for o in body), m, x, d, self.bank(a), fr['inner'], size, fr['drop'], nunder, len(pulls[:8]),
            ', '.join(pulls[:8]) or '{ 0, 0, 0 }', 'run_' + k if k in self.have else '0', letters(ins), letters(outs, hout), n, len(body), len(body) - len(more), n, len(addrs), n, len(imms),
            *self.standing(k, a, m, x, ins, outs, fr, nunder, size), self.read(k, a, ins, hin), n, len(dps), n, len(dbs), back_at, letters(A.shape(gone)), self.loose(k), k in self.above('C09A06'))

    def above(self, name):
        """The routines from which one is reached, itself among them."""
        if name not in self.ups:
            c, seen, work = self.c, set(), [self.P.by_id['fn_' + name][self.ver == 'jp']]
            ways = collections.defaultdict(set)
            for t in c.entry:
                for o in list(c.callers.get(t, ())) + list(c.jumps.get(t, ())):
                    ways[t].add(c.own[o])
            for o, ts in c.indirect.items():
                for t in ts:
                    ways[t].add(c.own[o])
            while work:
                e = work.pop()
                if e not in seen:
                    seen.add(e)
                    work += ways[e]
            self.ups[name] = {self.P.code_name(c, e) for e in seen}
        return self.ups[name]

    def loose(self, k):
        """The leftovers it passes on when the C calls the C."""
        got = 0
        for r in program.analysis.rows('leftover.csv'):
            if re.sub(r'_[ax]\d.*$', '', k) in self.above(r['routine']):
                got |= 5 if r['registers'] == 'Y' else 2
        return got

    # ---- building and running ----
    def build(self, partial=False):
        """partial: a file that does not compile yet counts as not written."""
        # The C as the tools see it: every routine by its address.
        for f in os.listdir(gen.INC):
            t = open(os.path.join(gen.INC, f)).read()
            gen.put(os.path.join(self.dir, 'inc', f), final.back(t) if f == 'routines.h' else t)
        self.sources()
        hdr = hashlib.sha1(b''.join(open(os.path.join(gen.INC, f), 'rb').read() for f in sorted(os.listdir(gen.INC)))).hexdigest() + self.ver
        objs = []

        def cc(j):
            s, salt = j
            obj = os.path.join(self.dir, os.path.basename(s) + '.' + hashlib.sha1((hdr + salt + open(s).read()).encode()).hexdigest()[:20] + '.o')
            objs.append(obj)
            if os.path.exists(obj):
                return ''
            r = subprocess.run(['clang', '-std=gnu11', '-O1', '-w', '-DJP=%d' % (self.ver == 'jp'), '-I', os.path.join(self.dir, 'inc'), '-I', HERE, '-I', self.dir, '-c', s, '-o', obj],
                               capture_output=True, text=True)
            if r.returncode:
                objs.remove(obj)
            return r.stderr if r.returncode else ''

        def every(jobs):
            with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
                return [(j[0], e) for j, e in zip(jobs, ex.map(cc, jobs)) if e]
        errs = every([(s, '') for s in self.src])
        for s, e in errs:
            print('does not compile: %s%s' % (os.path.basename(s), '' if partial else '\n' + e[:1200]))
            self.have -= self.where[s]
        if errs and not partial:
            return False
        self.facts()
        mns = sorted({m for m, _ in OPS.values()})
        modes = sorted({m for _, m in OPS.values()})
        t = 'enum { %s };\nenum { %s };\n' % (', '.join(m.upper() for m in mns), ', '.join(m.upper() for m in modes))
        for nm, f in (('op_mn', lambda i: OPS[i][0].upper()), ('op_mode', lambda i: OPS[i][1].upper()), ('op_len', lambda i: str(length(i, 1, 1)))):
            t += 'static const unsigned char %s[256] = { %s };\n' % (nm, ', '.join(f(i) for i in range(256)))
        gen.put(os.path.join(self.dir, 'ops.h'), t)
        im = R.image(self.ver)
        open(os.path.join(self.dir, 'image.bin'), 'wb').write(im)
        cm = bytearray(len(im))
        for o in self.c.ins:
            cm[o] = 1
        open(os.path.join(self.dir, 'code.bin'), 'wb').write(cm)
        salt = open(os.path.join(HERE, 'host.h')).read() + t
        errs = every([(os.path.join(self.dir, 'facts.c'), salt), (os.path.join(HERE, 'host.c'), salt)])
        for s, e in errs:
            print(e[:3000])
        if errs:
            return False
        for f in os.listdir(self.dir):
            if f.endswith('.o') and os.path.join(self.dir, f) not in objs:
                os.remove(os.path.join(self.dir, f))
        r = subprocess.run(['clang', '-o', os.path.join(self.dir, 'host'), '-Wl,-stack_size,0x8000000'] + objs, capture_output=True, text=True)
        if r.returncode:
            print(r.stderr[:3000])
        return not r.returncode

    def run(self, linked, cases, only):
        pieces = JOBS * 8       # small ones: a few routines take far longer than the rest

        def go(i):
            return subprocess.run([os.path.join(self.dir, 'host'), os.path.join(self.dir, 'image.bin'), os.path.join(self.dir, 'code.bin'), 'linked' if linked else 'alone',
                                   str(cases), str(i), str(pieces)] + only, capture_output=True, text=True)
        out = {}
        with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
            for i, r in enumerate(ex.map(go, range(pieces))):
                if r.returncode:
                    print('host %d ended with %d: %s' % (i, r.returncode, (r.stdout[-200:] + r.stderr[-300:])))
                for l in r.stdout.splitlines():
                    k, st, rest = (l.split(' ', 2) + [''])[:3]
                    out[k] = (st, rest)
        return out


def main():
    a = sys.argv[1:]
    opt = lambda n, d: int(a[a.index(n) + 1]) if n in a else d
    cases, plant, linked = opt('--cases', 1500), opt('--plant', 0), '--linked' in a
    rest = [x for i, x in enumerate(a) if not x.startswith('--') and not (i and a[i - 1] in ('--cases', '--plant'))]
    vers = [v for v in ('us', 'jp') if v in rest] or ['us', 'jp']
    only = [x for x in rest if x not in ('us', 'jp')]
    P = program.Program()
    for e, q in P.order:
        P.lines(e, q)
    gen.headers(P)
    path = os.path.join(R.BUILD, 'equiv.json')
    res = json.load(open(path)) if os.path.exists(path) else {}
    fail = False
    for v in vers:
        pick = []
        if plant:
            pick = random.Random(plant).sample(res.get(v, {}).get('ok', []), plant)
            only = pick
        s = Side(P, v, pick)
        if not s.build('--partial' in a):
            return 1
        out = s.run(linked, cases, only)
        size = {k: sum(s.c.ins[o][0] for o in s.c.body[e]) for k, e in s.ids}
        if plant:
            caught = [k for k in s.planted if out.get(k, ('',))[0] == 'FAIL']
            print('%s: %d routines broken on purpose, %d caught' % (v, len(s.planted), len(caught)))
            for k in sorted(set(s.planted) - set(caught)):
                print('   not caught: %s: %s (%s)' % (k, s.planted[k], ' '.join(out.get(k, ('?', '')))[:80]))
            continue
        # A routine stands only if it does at every width it is entered with.
        for k in s.width:
            b, st = P.forms[k][0], out.get(k, ('none', ''))
            if out.get(b, ('none',))[0] == 'ok' and st[0] != 'ok':
                out[b] = ('FAIL' if st[0] == 'FAIL' else 'untested', 'entered with the other width, %s: %s %s' % (k, *st))
        ok = [k for k in out if out[k][0] == 'ok' and k not in s.width]
        bad = [k for k in out if out[k][0] == 'FAIL' and k not in s.width]
        un = [k for k in out if out[k][0] == 'untested' and k not in s.width]
        cov = [int(x) for k in out for m in [re.search(r'covered (\d+) of (\d+)', out[k][1])] if m for x in m.groups()]
        print('%s%s: %d agree (%d bytes), %d differ (%d), %d could not be run (%d), %d not written; %d of %d instructions ran' % (
            v, ' linked' if linked else '', len(ok), sum(size[k] for k in ok), len(bad), sum(size[k] for k in bad), len(un), sum(size[k] for k in un),
            sum(1 for k in out if out[k][0] == 'none' and k not in s.width), sum(cov[::2]), sum(cov[1::2])))
        w = open(os.path.join(R.BUILD, 'equiv_%s%s.txt' % (v, '_linked' if linked else '')) if not only else os.path.join(OUT, 'last%s.txt' % TAG), 'w')
        for k in bad + un:
            w.write('%s %s %s\n' % (k, *out[k]))
        part = [k for k in ok if (lambda m: m and m.group(1) != m.group(2))(re.search(r'covered (\d+) of (\d+)', out[k][1]))]
        for k in part:
            w.write('%s partly %s\n' % (k, out[k][1]))
        w.close()
        for k in (bad + un)[:len(only) and 40]:
            print('  ', k, *out[k])
        fail |= bool(bad)
        if not only and not linked:
            res[v] = {'ok': ok, 'failed': bad, 'untested': [[k, out[k][1]] for k in un], 'partly': part,
                      'instructions_run': sum(cov[::2]), 'instructions': sum(cov[1::2])}
            with open(path + '.lock', 'w') as lock:         # another run may have the other version
                fcntl.flock(lock, fcntl.LOCK_EX)
                now = json.load(open(path)) if os.path.exists(path) else {}
                now[v] = res[v]
                json.dump(now, open(path, 'w'))
    return fail


if __name__ == '__main__':
    sys.exit(main())
