"""program.py: the two versions merged into one program.

A routine is known by its US address; one the Japanese version alone has, by
its Japanese address. Its lines are the US instructions with the Japanese
ones beside them where the two differ.
"""
import collections, os, pickle, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import analysis, forms, names, stackpar, rom as R  # noqa: E402
from analysis import Code, shape, under  # noqa: E402,F401
from versions import Side  # noqa: E402,F401
from codemap import rows  # noqa: E402
from isa65816 import OPS  # noqa: E402


def placeholder(s):
    return bool(re.fullmatch(r'j?(?:ram_7F|ram|sram|rom|mem|hw)_[0-9A-F]+', s))


class Program:
    def __init__(self):
        d = analysis.load()
        self.us, self.jp, self.pair = d['us'], d['jp'], d['pair']
        self.back = {b: a for a, b in self.pair.items()}
        self.ram, self.romn = names.read('ram'), names.read('rom')
        self.tags = names.tags()
        self.moved()
        self.routines()
        self.signatures()
        self.unnamed = collections.defaultdict(set)     # placeholder -> modules

    # ---- addresses ----
    def full(self, c, o):
        """The 24-bit address an instruction's operand names, or None."""
        mn, mode, v, n, m, x = c.text(o)
        if mode in ('rel', 'rell', 'imm', 'immm', 'immx', 'imp', 'acc', 'sr', 'sriy', 'blk') or mn in ('jsr', 'jmp', 'jsl', 'jml', 'pea'):
            if mn in ('jmp', 'jml') and mode in ('absi', 'absil'):
                return 0x7E0000 | v
            return None
        if mode.startswith('dp'):
            ds = c.pages(o)
            if len(ds) > 1 or analysis.FREE in ds or not ds and c.frame(o):
                return None
            return self.canon(v + min(ds or {0}))
        if mode in ('abs', 'absx', 'absy'):
            dbs = {b for b in c.db.get(o, ()) if b is not None} or {0}
            b = min(dbs)
            if v < 0x2000 and (b < 0x40 or b in (0x7E,)):
                return 0x7E0000 | v
            if 0 in dbs and 0x2000 <= v < 0x6000:
                # no register there, or a routine that also runs with bank $7E: work RAM
                # (the status line's code is the exception: only dead code enters it with $7E)
                b = 0 if v in names.HW and (len(dbs) == 1 or o >> 16 not in (1, 2) or 0x1E000 <= o < 0x1E800) or v == 0x217F else 0x7E
            elif len(dbs) > 1:
                b = max(q for q in dbs if q in (0x7E, 0x7F) or q >= 0xC0) if any(q in (0x7E, 0x7F) or q >= 0xC0 for q in dbs) else b
            return self.canon(b << 16 | v)
        return self.canon(v)

    @staticmethod
    def canon(a):
        b, q = a >> 16, a & 0xFFFF
        if (b < 0x40 or 0x80 <= b < 0xC0) and q < 0x2000:
            return 0x7E0000 | q
        if (b < 0x40 or 0x80 <= b < 0xC0) and 0x2000 <= q < 0x6000:
            return q
        if (b < 0x20 or 0x80 <= b < 0xA0) and q >= 0x8000:
            return 0xC00000 | (b & 0x1F) << 16 | q
        return a

    def moved(self):
        """US to Japanese addresses of data, from the matched operands."""
        votes = collections.defaultdict(collections.Counter)
        for o, q in self.pair.items():
            a, b = self.full(self.us, o), self.full(self.jp, q)
            if a is not None and b is not None and (a >> 16 == b >> 16 or a >= 0xC00000):
                votes[a][b] += 1
        self.to_jp = {a: c.most_common(1)[0][0] for a, c in votes.items()}
        for t, ts in self.us.map.tables.items():
            pass
        self.known = sorted(self.to_jp)

    def jp_addr(self, a):
        """Where a US data address lies in the Japanese version."""
        if a in self.to_jp:
            return self.to_jp[a]
        import bisect
        i = bisect.bisect_right(self.known, a) - 1
        lo = self.known[i] if i >= 0 else None
        hi = self.known[i + 1] if i + 1 < len(self.known) else None
        best = min((k for k in (lo, hi) if k is not None and k >> 16 == a >> 16), key=lambda k: abs(k - a), default=None)
        return a if best is None else a + self.to_jp[best] - best

    def name(self, a, mod):
        """An address's name: (symbol, offset)."""
        if a < 0x10000:
            if a in names.HW:
                return names.HW[a], 0
            if a + 1 in names.HW:       # a word of which only the high byte reaches a register
                return names.HW[a + 1], -1
            self.unnamed['hw_%04X' % a].add(mod)
            return 'hw_%04X' % a, 0
        t = self.ram if a < 0xC00000 else self.romn
        for m in (mod, 'common'):
            r = t[m].find(a) if m in t else None
            if r:
                return r
        if a >= 0xC00000:
            for m in names.MODULES:
                r = t[m].find(a)
                if r:
                    return r
        s = self.place(a)
        if mod != 'none':
            self.unnamed[s].add(mod)
        return s, 0

    def name_jp(self, a):
        """The same for a place only the Japanese version has."""
        if a in names.HW:
            return names.HW[a], 0
        r = (self.ram if a < 0xC00000 else self.romn)['jp'].find(a)
        return r or ('j' + (self.place(a) if a >= 0x10000 else 'hw_%04X' % a), 0)

    @staticmethod
    def place(a):
        b, q = a >> 16, a & 0xFFFF
        return 'ram_%04X' % q if b == 0x7E else 'ram_7F%04X' % q if b == 0x7F else 'sram_%04X' % q if b in (0x30, 0x31) else \
            'rom_%06X' % a if a >= 0xC00000 else 'mem_%06X' % a

    def form(self, c, o, t, inside=None):
        """The ending of the name of routine t as instruction o reaches it:
        '' or a width; inside is the width form o itself runs in."""
        w = c.forms[inside]['out'].get((o, t)) if inside else None
        w = w or c.form.get((o, t))
        return forms.suffix(c, t, w) if w else ''

    def pointed(self, e, q):
        """The code keeps this routine's address as a pointer."""
        return any(a is not None and {'pointer', 'vector', 'handler'} & set(c.map.entries.get(a, ())) for c, a in ((self.us, e), (self.jp, q)))

    # ---- routines ----
    def routines(self):
        u, j = self.us, self.jp
        self.list = []
        for e in u.entry:
            self.list.append((e, self.pair.get(e)))
        jp_only = [(None, e) for e in j.entry if e not in self.back]
        # A Japanese-only routine is filed after the US one before it.
        self.jponly = jp_only
        # pieces: ident -> the ident of the routine whose C does their work
        self.parts = {self.ident(int(r['us'], 16) - 0xC00000): self.ident(int(r['of_us'], 16) - 0xC00000) for r in rows('parts.csv')}
        self.order = []
        ju = sorted((q, e) for e, q in self.list if q is not None)
        import bisect
        ks = [k for k, _ in ju]
        after = collections.defaultdict(list)
        for _, q in jp_only:
            i = bisect.bisect_right(ks, q) - 1
            after[ju[i][1] if i >= 0 else u.entry[0]].append(q)
        for e, q in self.list:
            self.order.append((e, q))
            for k in after[e]:
                self.order.append((None, k))

    @property
    def by_id(self):
        if not hasattr(self, '_ids'):
            self._ids = {self.rid(e, q): (e, q) for e, q in self.order}
        return self._ids

    def ident(self, e, jp=False):
        """The routine's name in the C while it is written."""
        return ('fj_%06X' if jp else 'fn_%06X') % R.addr(e)

    def ident_jp(self, q):
        return self.ident(self.back[q]) if q in self.back else self.ident(q, True)

    def rid(self, e, q):
        return self.ident(e) if e is not None else self.ident_jp(q)

    # ---- signatures ----
    def signatures(self):
        """Every routine's inputs and outputs, the same for both versions, and
        what each jump table's dispatcher takes and gives."""
        inn, out, drop = {}, {}, set()
        self.bugs = {int(r['us'], 16) - 0xC00000 for r in rows('stack_bugs.csv')}
        self.bugs |= {self.pair[o] for o in self.bugs if o in self.pair}
        self.frame = {}         # (version, entry) -> what its stack must hold
        extra, given = {}, {}
        args = stackpar.arguments()
        dead = {int(r['us'], 16) - 0xC00000 for r in rows('stack_dead.csv')}
        self.under = {}         # (version, entry) -> the caller's stack bytes it reads, writes
        for c, ident in ((self.us, self.ident), (self.jp, self.ident_jp)):
            for e in c.entry:
                k = ident(e)
                inn[k] = inn.get(k, 0) | c.input[e]
                out[k] = out.get(k, 0) | c.liveout[e]
                f = self.stack_frame(c, e)
                if e in args[c.side.ver]:
                    f.update(drop=False, pulls=[])
                self.frame[c.side.ver, e] = f
                if f['drop']:
                    drop.add(k)
                n = 0
                for p in f['pulls']:
                    if p['reg'] and not f['drop']:
                        n += 1
                        if p['live']:
                            extra.setdefault(k, {})['s%d' % n] = 'u8' if p['size'] == 1 else 'u16'
                            p['param'] = 's%d' % n
            # One whose callee pulls its return address too, and more.
            for r in rows('drops.csv') if c is self.jp else ():
                e, o = (int(r[z], 16) - 0xC00000 for z in ('jp', 'by'))
                pulls = [dict(p, param=None) for p in self.frame['jp', c.call[o][0]]['pulls']]
                k = self.frame['jp', e]['inner']
                while k > 0:
                    k -= pulls.pop(0)['size']
                self.frame['jp', e].update(drop=True, pulls=pulls)
                drop.add(ident(e))
            for e, (i, o) in stackpar.find(c, args[c.side.ver]).items():
                if (e if c is self.us else self.back.get(e)) in dead:
                    o = {}
                self.under[c.side.ver, e] = i, o
                k = ident(e)
                for d, s in i.items():
                    extra.setdefault(k, {})['stack%d' % d] = 'u8' if s == 1 else 'u16'
                for d, s in o.items():
                    given.setdefault(k, {})['stack%d' % d] = 'u8' if s == 1 else 'u16'
        self.given = given
        # What one version sets and the other leaves as it was: that one is given it.
        for c, ident in ((self.us, self.ident), (self.jp, self.ident_jp)):
            for e in c.entry:
                k = ident(e)
                more = out[k] & ~c.liveout[e] & c.keeps[e]
                if more:
                    want = 0
                    for o in c.callers.get(e, ()):
                        want |= c.after[o]
                    for o in c.jumps.get(e, ()):
                        want |= out[ident(c.own[o])] if ident(c.own[o]) != k else 0
                    inn[k] |= more & want
        self.paged = {ident(e) for c, ident in ((self.us, self.ident), (self.jp, self.ident_jp))
                      for e in c.entry if e in c.heir and (len(c.pages(e)) > 1 or analysis.FREE in c.pages(e))}
        for k in self.paged:
            extra.setdefault(k, {})['dp'] = 'u16'
        self.banks = {r['routine']: [int(b, 16) for b in r['banks'].split()] for r in rows('banks.csv')}
        for k in self.banks:
            extra.setdefault(k, {})['db'] = 'u8'
        self.sig = {k: (shape(inn[k]) + sorted(extra.get(k, {}).items()),
                        shape(out[k]) + sorted(given.get(k, {}).items()) + ([('drop', 'bool')] if k in drop else [])) for k in inn}
        self.mask = {k: (inn[k], out[k]) for k in inn}
        # The same routine entered with registers of another width.
        self.forms, masks = {}, {}      # name -> (its routine's name, (m, x), us entry, jp entry)
        for c, ident in ((self.us, self.ident), (self.jp, self.ident_jp)):
            for (e, w), f in c.forms.items():
                b = ident(e)
                k = b + forms.suffix(c, e, w)
                i, o = masks.get(k, (0, 0))
                masks[k] = (i | f['in'], o | f['live'])
                old = self.forms.get(k, (b, w, None, None))
                self.forms[k] = (b, w, e, old[3]) if c is self.us else (b, w, old[2], e)
        for k, (i, o) in masks.items():
            b = self.forms[k][0]
            self.mask[k] = (i, o)
            self.sig[k] = (shape(i) + sorted(extra.get(b, {}).items()), shape(o) + sorted(given.get(b, {}).items()) + ([('drop', 'bool')] if b in drop else []))
        self.dispatchers(extra)

    def stack_frame(self, c, e):
        ways = sorted(under(c, e, self.bugs)) or [('none', (), 0)]
        long = max(ways, key=lambda w: len(w[1]))
        end = next((w[0] for w in ways if w[0] in ('rts', 'rtl', 'rti')), 'none')
        callers = c.callers.get(e, ())
        jsl = bool(callers) and all(c.text(o)[0] == 'jsl' for o in callers)
        pulls = []
        for o in long[1]:
            mn, mode, v, n, m, x = c.text(o)
            k = {'plp': 1, 'plb': 1, 'pld': 2}.get(mn) or (2 - m if mn == 'pla' else 2 - x)
            nx = c.succ[o][0] if c.succ[o] else o
            pulls.append({'op': mn, 'size': k, 'reg': mn in ('pla', 'plx', 'ply'), 'at': o, 'next': nx,
                          'live': bool(c.after.get(o, 0) & analysis.usedef(mn, mode, m, x, v)[1] & ~analysis.NZ), 'param': None})
        inner = 3 if jsl or not callers and end == 'rtl' else 4 if end == 'rti' else 2
        # jumped to with nothing pushed: it returns by one way and past the jumper's caller by another
        both = not callers and bool(pulls) and any(w[0] == 'rts' and not w[1] for w in ways)
        inner = 2 if both else inner
        isdrop = bool(pulls and (callers or both))
        if isdrop:
            k = 0
            while pulls and k < inner:
                k += pulls.pop(0)['size']
        return {'end': long[0] if long[1] else end, 'inner': inner, 'drop': isdrop, 'pulls': pulls}

    def dispatchers(self, extra):
        """A jump table (or a jump through a work RAM pointer) is one function
        in the C: it takes the index (or the pointer) and the registers its
        routines read, and gives what is read after them."""
        self.disp = {}      # name -> {sites, members per version, ins, outs}
        for c, ident in ((self.us, self.ident), (self.jp, self.ident_jp)):
            ver = c.side.ver
            for o in c.side.list:
                mn, mode, v, *_ = c.text(o)
                if o in c.indirect:
                    k = 'jmp_%06X' % R.addr(o if c is self.us else self.back[o])
                    mem = [(q & 0xFFFF, q) for q in c.indirect[o]]
                elif mode == 'absxi':
                    t = o & ~0xFFFF | v
                    if t not in c.map.tables:
                        continue
                    k = 'tbl_%06X' % R.addr(t if c is self.us else self.table_back().get(t, t))
                    un = c.map.unused.get(t, ())
                    mem = [(2 * i, q if i not in un and q in c.input else None) for i, q in enumerate(c.map.tables[t])]
                else:
                    continue
                d = self.disp.setdefault(k, {'sites': set(), 'us': None, 'jp': None, 'in': 0, 'out': 0, 'drop': False, 'at': {}})
                d['sites'].add((ver, o))
                d[ver] = mem
                d['at'][ver] = o if o in c.indirect else o & ~0xFFFF | v
                if o in c.call:
                    live = 0
                    for t in c.succ[o]:
                        live |= c.before[t]
                else:
                    live = c.liveout[c.own[o]]
                if o in c.wide:
                    live &= c.wide[o][1]
                may = 0
                for _, q in mem:
                    if q is not None:
                        i, _o = self.mask[ident(q)]
                        d['in'] |= i & (c.wide[o][0] if o in c.wide else -1)
                        may |= c.may[q]
                        d['drop'] |= self.frame[ver, q]['drop']
                d['out'] |= live & may
                for _, q in mem:    # what one leaves alone must be handed in
                    if q is not None and o not in c.wide:
                        d['in'] |= d['out'] & ~(c.must[q] & ~c.keeps[q])
        for k, d in self.disp.items():
            arg = ('ptr', 'u16') if k.startswith('jmp_') else ('index', 'u16')
            si, so, need = {}, {}, set()
            for c, ident in ((self.us, self.ident), (self.jp, self.ident_jp)):
                for _, q in d[c.side.ver] or ():
                    if q is not None:
                        i, o = self.under.get((c.side.ver, q), ({}, {}))
                        si.update(i)
                        so.update(o)
            for c in (self.us, self.jp):
                for _, q in d[c.side.ver] or ():
                    if q is not None:   # what one does not write comes back as it was
                        i, o = self.under.get((c.side.ver, q), ({}, {}))
                        si.update({n: s for n, s in so.items() if n not in o})
            kind = lambda t: [('stack%d' % n, 'u8' if s == 1 else 'u16') for n, s in sorted(t.items())]
            pulled = {}         # what the jumping routine had pushed for them
            for v, name in (('us', self.ident), ('jp', self.ident_jp)):
                for _, q in d[v] or ():
                    if q is not None:
                        pulled.update({n: t for n, t in extra.get(name(q), {}).items() if n[1:].isdigit() or n in ('dp', 'db')})
            d['sig'] = ([arg] + shape(d['in']) + sorted(pulled.items()) + kind(si), shape(d['out']) + kind(so) + ([('drop', 'bool')] if d['drop'] else []))
            self.sig[k] = d['sig']

    @staticmethod
    def ret_type(out):
        if not out:
            return 'void'
        if len(out) == 1:
            return out[0][1]
        return 'struct r_' + '_'.join(n if n.startswith('stack') else n + {'u16': '16', 'u8': '8', 'bool': ''}[t] for n, t in out)

    def halves(self, k):
        """The registers of which only the high byte counts: (in, out)."""
        H = ((analysis.AL, analysis.AH, 'A'), (analysis.XL, analysis.XH, 'X'), (analysis.YL, analysis.YH, 'Y'))
        return tuple([n for lo, hi, n in H if m & hi and not m & lo] for m in self.mask.get(k, (0, 0)))

    def proto(self, k):
        i, o = self.sig[k]
        return '%s %s(%s)' % (self.ret_type(o), k, ', '.join('%s %s' % (t, n) for n, t in i) or 'void')

    # ---- listings ----
    def labels(self, e, q):
        """Local labels of one routine: US offset -> name, Japanese offset -> name."""
        lu, lj, n = {}, {}, 0
        if e is not None:
            for o in self.us.body[e]:
                for t in self.us.succ[o]:
                    if self.us.own[t] == e and t != e and (t != o + self.us.ins[o][0] or OPS[self.us.rom[o]][0][0] in 'bj' and OPS[self.us.rom[o]][1] in ('rel', 'rell', 'abs') and self.us.side.operand(o)[1] & 0xFFFF == t & 0xFFFF):
                        lu[t] = None
        if q is not None:
            for o in self.jp.body[q]:
                for t in self.jp.succ[o]:
                    if self.jp.own[t] == q and t != q and (t != o + self.jp.ins[o][0] or OPS[self.jp.rom[o]][0][0] in 'bj' and OPS[self.jp.rom[o]][1] in ('rel', 'rell', 'abs') and self.jp.side.operand(o)[1] & 0xFFFF == t & 0xFFFF):
                        if t in self.back and e is not None and self.us.own.get(self.back[t]) == e:
                            lu[self.back[t]] = None
                        else:
                            lj[t] = None
        for i, t in enumerate(sorted(lu)):
            lu[t] = 'L%d' % (i + 1)
        for i, t in enumerate(sorted(lj)):
            lj[t] = 'J%d' % (i + 1)
        for t in lu:
            if t in self.pair:
                lj.setdefault(self.pair[t], lu[t])
        return lu, lj

    def code_name(self, c, t):
        return self.ident(t) if c is self.us else self.ident_jp(t)

    def text(self, c, o, lab):
        """An instruction in names: (mnemonic, size letter, operand pattern, operand).
        The operand is a string that is the same in both versions when it means
        the same thing."""
        mn, mode, v, n, m, x = c.text(o)
        mod = names.module(o)
        fmt = {'dp': '%s', 'dpx': '%s,x', 'dpy': '%s,y', 'dpi': '(%s)', 'dpxi': '(%s,x)', 'dpiy': '(%s),y', 'dpil': '[%s]',
               'dpily': '[%s],y', 'sr': '%s,s', 'sriy': '(%s,s),y', 'abs': '%s', 'absx': '%s,x', 'absy': '%s,y', 'absi': '(%s)',
               'absxi': '(%s,x)', 'absil': '[%s]', 'long': '%s', 'longx': '%s,x', 'rel': '%s', 'rell': '%s'}
        size = {1: '', 2: 'b', 3: 'w', 4: 'l'}[n]
        if mode == 'imp':
            return mn, '', ''
        if mode == 'acc':
            return mn, '', 'a'
        if mode in ('imm', 'immm', 'immx'):
            t = o & ~0xFFFF | v
            if n == 3 and t in c.input and ({'pointer', 'vector'} & set(c.map.entries.get(t, ())) or 0x20000 <= o < 0x2A000 and 'handler' in c.map.entries.get(t, ())):
                return mn, size, '#at_' + self.code_name(c, t)
            return mn, size, '#$%0*X' % (2 * (n - 1), v)
        if mode == 'blk':
            return mn, '', '$%02X,$%02X' % (v & 255, v >> 8)
        if mode in ('rel', 'rell') and mn != 'per':
            return mn, '', lab[v] if v in lab else self.code_name(c, v) if v in c.body else '$%06X' % R.addr(v)
        if mn in ('jsr', 'jmp', 'jsl', 'jml') and mode in ('abs', 'long'):
            t = (o & ~0xFFFF | v) if mode == 'abs' else R.off(v)
            if t is not None and t in lab:
                return mn, size, lab[t]
            if t is not None and t in c.body:
                return mn, size, self.code_name(c, t)
            # code outside the image, or none: it goes by the place's name
        if mode == 'absxi':
            t = o & ~0xFFFF | v
            k = t if c is self.us else self.table_back().get(t, t)
            return mn, size, fmt[mode] % ('tbl_%06X' % R.addr(k))
        if mode in ('sr', 'sriy') or mn in ('pea', 'per'):
            return mn, size, fmt.get(mode, '%s') % ('$%0*X' % (2 * (n - 1), v))
        if mode.startswith('dp') and self.full(c, o) is None:     # a local or argument in the stack, or a page of several
            return mn, size, fmt[mode] % (('fp+%d' if c.frame(o) else 'dp+%d') % v)
        a = self.canon(v) if mn in ('jsr', 'jmp', 'jsl', 'jml') else self.full(c, o)
        if c is self.jp:
            j, a = a, self.us_addr(o, a)
            if a is None:       # a place only the Japanese version has
                s, k = self.name_jp(j)
                if placeholder(s):
                    self.unnamed[s].add(mod)
                return mn, size, fmt[mode] % (s + ('+%d' % k if k else ''))
        s, k = self.name(a, mod)
        if k > 0 and c is self.jp:      # it may lie further in in one version than in the other
            k = j - self.jp_addr(a - k)
            if not -1024 < k < 0x8000:
                s, k = self.place(a), 0
                self.unnamed[s].add(mod)
        return mn, size, fmt[mode] % (s + ('%+d' % k if k else ''))

    def table_back(self):
        if not hasattr(self, '_tb'):
            self._tb = {}
            for o, q in self.pair.items():
                if self.us.rom[o] in (0x7C, 0xFC) and self.jp.rom[q] in (0x7C, 0xFC):
                    self._tb[q & ~0xFFFF | self.jp.side.operand(q)[1]] = o & ~0xFFFF | self.us.side.operand(o)[1]
        return self._tb

    def us_addr(self, q, a):
        """The US address a Japanese operand stands for."""
        o = self.back.get(q)
        if o is not None:
            b = self.full(self.us, o)
            if b is not None and self.jp_addr(b) == a:
                return b
        if not hasattr(self, '_inv'):
            self._inv = {}
            for u, j in self.to_jp.items():
                self._inv.setdefault(j, u)
        if a in self._inv and self.jp_addr(self._inv[a]) == a:
            return self._inv[a]
        # by the shift of the nearest known place
        for d in range(0, 0x400):
            for k in (a - d, a + d):
                if k in self._inv:
                    u = self._inv[k] + (a - k)
                    if self.jp_addr(u) == a:
                        return u
        return a if self.jp_addr(a) == a else None

    def lines(self, e, q):
        """The routine's merged lines: (which, label, offset, (mn, size, operand)).
        which is '' in both versions, 'us' or 'jp' in one."""
        lu, lj = self.labels(e, q)
        ub = self.us.body[e] if e is not None else []
        jb = self.jp.body[q] if q is not None else []
        out, k = [], 0
        jset = set(jb)
        for o in ub:
            p = self.pair.get(o)
            if p in jset:
                while k < len(jb) and jb[k] < p:
                    out.append(('jp', lj.get(jb[k]), jb[k], self.text(self.jp, jb[k], lj))); k += 1
                tu, tj = self.text(self.us, o, lu), self.text(self.jp, p, lj)
                if tu == tj:
                    out.append(('', lu.get(o), o, tu))
                else:
                    out.append(('us', lu.get(o), o, tu))
                    out.append(('jp', lj.get(p), p, tj))
                k += 1
            else:
                out.append(('us', lu.get(o), o, self.text(self.us, o, lu)))
        while k < len(jb):
            out.append(('jp', lj.get(jb[k]), jb[k], self.text(self.jp, jb[k], lj))); k += 1
        return out
