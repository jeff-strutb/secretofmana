#!/usr/bin/env python3
"""codemap.py: the static code map of a ROM, found by following the code.

Every instruction is decoded from known entries with the M and X widths that
reach it. A routine's exit widths are carried back to its callers, and PHP
and PLP are followed, so the widths after a call are the callee's, not a
guess. JMP and JSR (abs,X) tables are read to their full length.

Seeds: the vectors, the jump tables at the head of each code bank, and
config/som/seeds.csv (handlers reached through RAM pointers, code run from
RAM), each with the place that shows it is code.

    codemap.py us|jp [--gaps]
"""
import csv, os, pickle, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rom as R  # noqa: E402
from isa65816 import OPS, length  # noqa: E402

BAD = {0x42, 0xDB, 0x02, 0x00}


def rows(name):
    p = os.path.join(R.ROOT, 'config', 'som', name)
    return list(csv.DictReader(l for l in open(p) if not l.startswith('#')))


class Map:
    def __init__(self, ver, forbid=(), stops=(), shut=()):
        self.ver, self.rom, self.forbid, self.stops = ver, R.image(ver), set(forbid), set(stops)
        self.shut = set(shut)   # (call, m, x): a width that call does not come back with
        self.ins = {}       # offset -> set of (m, x)
        self.exits = {}     # (entry, m, x) -> set of (m, x)
        self.callers = {}   # (entry, m, x) -> set of contexts to redo
        self.entries = {}   # routine entry offset -> set of how found
        self.tables = {}    # table offset -> [targets]
        self.calls = {}     # call instruction offset -> targets
        self.bad = []
        self.refs = {}
        self.queue = []
        self.data = bytearray(len(self.rom))
        for r in rows('not_code.csv'):
            if r[ver]:
                a, b = (R.off(int(q, 16)) for q in r[ver].split('-'))
                self.data[a:b + 1] = b'\1' * (b + 1 - a)
        self.unused = {}    # table offset -> places that hold no routine
        self.done = set()
        self.through = {int(r[ver], 16) - 0xC00000 for r in rows('indirect.csv')}
        self.back = {int(r[ver], 16) - 0xC00000: [int(a, 16) - 0xC00000 for a in r['to_' + ver].split()] for r in rows('returns.csv') if r[ver]}
        self.pops = {(o, t): int(z) for r in rows('returns.csv') if r[ver] for o in [int(r[ver], 16) - 0xC00000] for t, z in zip(self.back[o], r['pops'].split())}
        self.moved = {int(r[ver], 16) - 0xC00000: int(r['to_' + ver], 16) - 0xC00000 for r in rows('ram_calls.csv') if r[ver]}
        self.pins = {int(r[ver], 16) - 0xC00000: (int(r['m']), int(r['x'])) for r in rows('widths.csv') if r[ver]}
        for a, m, x, why in self.seeds():
            self.want(a - 0xC00000 if a >= 0xC00000 else R.off(a), m, x, why)
        for a, n, m, x, skip in self.ptables():
            o = a - 0xC00000
            ts = [(o & ~0xFFFF) | self.rom[o + 2 * i] | self.rom[o + 2 * i + 1] << 8 for i in range(n)]
            self.unused[o] = skip
            self.tables[o] = ts
            if m is not None:
                for t in ts:
                    self.want(t, m, x, 'table')
        self.run()
        self.pointers()
        self.orphans()

    def ptables(self):
        """config/som/tables.csv: tables whose length or use the code alone does
        not show. m and x blank: read by a JMP or JSR (abs,X), only the count given."""
        p = os.path.join(R.ROOT, 'config', 'som', 'tables.csv')
        for r in csv.DictReader(l for l in open(p) if not l.startswith('#')):
            if r[self.ver]:
                yield (int(r[self.ver], 16), int(r['count']), int(r['m']) if r['m'] else None,
                       int(r['x']) if r['x'] else None, {int(i) for i in r['unused'].split()})

    def clean(self, o, m, x):
        """Code from o at these widths decodes to its ends without meeting data,
        the middle of a known instruction, or a call to what is not code. The
        bytes it covers, or None."""
        got, work, ok = {}, [(o, m, x)], False
        while work:
            o, m, x = work.pop()
            while True:
                if o in got:
                    break
                if o in self.ins:
                    ok = True
                    break
                op = self.rom[o]
                n = length(op, m, x)
                if op in BAD or self.data[o] or op == 0xFF == self.rom[o + 1] or o + n >= len(self.rom) or any(self.cov[o:o + n]) or (o ^ (o + n)) >> 16:
                    return None
                got[o] = n
                arg = int.from_bytes(self.rom[o + 1:o + n], 'little')
                mn, mode = OPS[op]
                nxt = o + n
                if op == 0xC2:
                    m, x = (0 if arg & 0x20 else m), (0 if arg & 0x10 else x)
                elif op == 0xE2:
                    m, x = (1 if arg & 0x20 else m), (1 if arg & 0x10 else x)
                elif op in (0x20, 0x22):
                    t = ((o & ~0xFFFF) | arg) if op == 0x20 else R.off(arg)
                    if t is None or (t not in self.ins and (self.cov[t] or not self.plausible(t, m, x))):
                        return None
                elif op in (0x4C, 0x5C):
                    t = ((o & ~0xFFFF) | arg) if op == 0x4C else R.off(arg)
                    if t is None or (t not in self.ins and self.cov[t]):
                        return None
                    work.append((t, m, x))
                    ok = True
                    break
                elif op in (0x60, 0x6B, 0x40):
                    ok = True
                    break
                elif op == 0x7C:
                    t = (o & ~0xFFFF) | arg
                    w = (o & ~0xFFFF) | self.rom[t] | self.rom[t + 1] << 8
                    if self.cov[t] or t in self.ins or not self.plausible(w, m, x):
                        return None
                    ok = True
                    break
                elif op in (0x6C, 0xDC, 0xFC):
                    return None
                elif mode in ('rel', 'rell') and mn != 'per':
                    w = 8 if mode == 'rel' else 16
                    t = (o & ~0xFFFF) | ((nxt + (arg - (1 << w) if arg >> (w - 1) else arg)) & 0xFFFF)
                    if t not in self.ins and self.cov[t]:
                        return None
                    if mn in ('bra', 'brl'):
                        o = t
                        continue
                    work.append((t, m, x))
                o = nxt
        # Each instruction owns its bytes.
        own = set()
        for q, n in got.items():
            for i in range(q, q + n):
                if i in own:
                    return None
                own.add(i)
        return got if ok and got else None

    # The widths a bank's code runs with between routines.
    WIDTHS = {b: (1, 0) for b in (0, 1, 2, 0x10, 0x13, 0x1C, 0x20)}

    def usual(self, o):
        """The low part of bank C2 (the actors) runs with A and the index
        registers both 16 bits wide."""
        return (0, 0) if 0x20000 <= o < 0x2A000 else self.WIDTHS[o >> 16]

    def taker(self, o, takers):
        """The instruction at o takes the address just loaded as a routine's."""
        f, v = self.rom[o], self.rom[o + 1] | self.rom[o + 2] << 8
        return f in (0x20, 0x4C) and (o & ~0xFFFF | v) in takers or f in (0x8E, 0x8C, 0x8D) and v in takers or f in (0x86, 0x84, 0x85) and v & 255 in takers

    def pointers(self):
        """Handlers named by an immediate: LDX/LDY #addr then a call or a store
        that config/som/pointer_takers.csv lists."""
        takers = {int(r[self.ver], 16) for r in rows('pointer_takers.csv')}
        takers = {a - 0xC00000 if a >= 0xC00000 else R.off(a) if a >= 0x10000 else a for a in takers}
        while True:
            self.cov = self.cover()
            n = 0
            for o in sorted(self.ins):
                op, b = self.rom[o], o >> 16
                if op in (0xA0, 0xA2, 0xA9) and b in self.WIDTHS and any(length(op, m, x) == 3 for m, x in self.ins[o]):
                    t = (b << 16) | self.rom[o + 1] | self.rom[o + 2] << 8
                    f = self.taker(o + 3, takers)
                    if not f or t & 0xFFFF < 0x100 or self.data[t]:
                        continue
                    m, x = self.usual(o)
                    task = op == 0xA0 and self.rom[o + 3] in (0x20, 0x4C)
                    why = 'pointer' if self.rom[o + 3] in (0x20, 0x4C, 0x86) else 'vector'
                    if t in self.ins:       # found another way already
                        if task and why not in self.entries.get(t, ()):
                            self.want(t, m, x, why)
                            n += 1
                        continue
                    if self.cov[t] or not task and not self.after_end(t):
                        continue
                    if self.clean(t, m, x):
                        self.want(t, m, x, why)
                        n += 1
            self.run()
            if not n:
                return

    def after_end(self, t):
        """Code or a table ends just before t."""
        for n in (1, 2, 3, 4):
            q = t - n
            if q in self.ins:
                return self.rom[q] in (0x60, 0x6B, 0x40, 0x4C, 0x5C, 0x80, 0x7C, 0x6C)
        return any(q <= t <= q + 2 * len(ts) for q, ts in self.tables.items())

    def orphans(self):
        """Code nothing names: it follows the end of code, decodes cleanly and
        uses only the instructions the known code uses."""
        use = {}
        for o in self.ins:
            k = self.rom[o]
            use[k] = use.get(k, 0) + 1
        while True:
            self.cov = self.cover()
            n = 0
            for o in sorted(self.ins):
                b = o >> 16
                if self.rom[o] not in (0x60, 0x6B, 0x40, 0x4C, 0x5C, 0x80) or b not in self.WIDTHS:
                    continue
                m, x = next(iter(self.ins[o]))
                t = o + length(self.rom[o], m, x)
                if self.cov[t] or t in self.tables:
                    continue
                for w in dict.fromkeys(((m, x), self.usual(t))):
                    got = self.clean(t, *w)
                    if got and any(use.get(self.rom[q], 0) < 3 for q in got):
                        continue
                    if got and (len(got) >= 3 or self.rom[t + 1] == 0x7C or self.stub(t)):
                        self.want(t, *w, 'orphan')
                        n += 1
                        break
            self.run()
            if not n:
                return

    def stub(self, t):
        """A call and a return."""
        op = self.rom[t]
        return op == 0x20 and self.rom[t + 3] in (0x60, 0x6B) or op == 0x22 and self.rom[t + 4] in (0x60, 0x6B)

    def seeds(self):
        out = [(0xC08004, 1, 1, "reset")]
        p = os.path.join(R.ROOT, 'config', 'som', 'seeds.csv')
        if os.path.exists(p):
            for r in csv.DictReader(l for l in open(p) if not l.startswith('#')):
                if r[self.ver]:
                    out.append((int(r[self.ver], 16), int(r['m']), int(r['x']), 'seed'))
        for r in rows('handlers.csv'):
            if r[self.ver]:
                out.append((int(r[self.ver], 16), 0, 0, 'handler'))
        return out

    def want(self, o, m, x, why):
        if o is None:
            return None
        self.entries.setdefault(o, set()).add(why)
        k = (o, m, x)
        if k not in self.exits:
            self.exits[k] = set()
            self.queue.append(k)
        return k

    def table(self, t, m=1, x=1):
        if t in self.tables:
            return [v for i, v in enumerate(self.tables[t]) if i not in self.unused.get(t, ())]
        bank, out, i, lim = t & ~0xFFFF, [], 0, (t & 0xFFFF) + 512
        while (t & 0xFFFF) + 2 * i < lim:
            q = t + 2 * i
            if q in self.ins or q != t and q in self.stops:
                break
            w = self.rom[q] | self.rom[q + 1] << 8
            if not self.plausible(bank | w, m, x):
                break
            if w > (t & 0xFFFF):
                lim = min(lim, w)
            out.append(bank | w)
            i += 1
        self.tables[t] = out
        return out

    def plausible(self, o, m, x):
        for _ in range(12):
            if o >= len(self.rom) - 4 or self.rom[o] in BAD:
                return False
            op = self.rom[o]
            if op in (0x60, 0x6B, 0x40, 0x4C, 0x5C, 0x80):
                return True
            if op == 0xC2:
                m &= not self.rom[o + 1] & 0x20; x &= not self.rom[o + 1] & 0x10
            if op == 0xE2:
                m |= bool(self.rom[o + 1] & 0x20); x |= bool(self.rom[o + 1] & 0x10)
            o += length(op, m, x)
        return True

    def run(self):
        while self.queue:
            k = self.queue.pop()
            self.func(k)

    def call(self, ctx, o, m, x, why):
        if (o, m, x) in self.forbid:
            return set()
        k = self.want(o, m, x, why)
        if k is None:
            return {(m, x)}
        self.callers.setdefault(k, set()).add(ctx)
        return self.exits[k]

    def func(self, ctx):
        entry, m0, x0 = ctx
        seen, work, exits = set(), [(entry, m0, x0, ())], set()
        while work:
            st = work.pop()
            if st in seen:
                continue
            seen.add(st)
            o, m, x, ps = st
            if o >= len(self.rom) or (m, x) != self.pins.get(o, (m, x)):
                continue
            op = self.rom[o]
            if op in BAD or self.data[o]:
                self.bad.append((o, op, ctx))
                continue
            self.ins.setdefault(o, set()).add((m, x))
            n = length(op, m, x)
            mn, mode = OPS[op]
            bank, nxt = o & ~0xFFFF, o + n
            arg = int.from_bytes(self.rom[o + 1:o + n], 'little')
            if op == 0xC2:
                m, x = (0 if arg & 0x20 else m), (0 if arg & 0x10 else x)
            elif op == 0xE2:
                m, x = (1 if arg & 0x20 else m), (1 if arg & 0x10 else x)
            elif op == 0x08:
                ps = (ps + ((m, x),))[-6:]
            elif op == 0x28 and ps:
                m, x = ps[-1]; ps = ps[:-1]
            if mode in ('rel', 'rell'):
                w = 8 if mode == 'rel' else 16
                d = arg - (1 << w) if arg >> (w - 1) else arg
                if mn != 'per':
                    t = bank | ((nxt + d) & 0xFFFF)
                    work.append((t, m, x, ps))
                    if mn in ('bra', 'brl'):
                        continue
            elif op in (0x4C, 0x5C):
                t = (bank | arg) if op == 0x4C else R.off(arg)
                self.calls.setdefault(o, set()).add(t if t is not None else arg | 1 << 32)
                if t is not None:
                    work.append((t, m, x, ps))
                continue
            elif op in (0x20, 0x22):
                t = self.moved.get(o, (bank | arg) if op == 0x20 else R.off(arg))
                self.calls.setdefault(o, set()).add(t if t is not None else arg | 1 << 32)
                if t is not None:
                    for em, ex in list(self.call(ctx, t, m, x, 'jsr' if op == 0x20 else 'jsl')):
                        if (o, em, ex) not in self.shut:
                            work.append((nxt, em, ex, ps))
                    continue
            elif op in (0x7C, 0xFC):
                ts = self.table(bank | arg, m, x)
                self.calls.setdefault(o, set()).update(ts)
                out = set()
                for t in ts:
                    if op == 0x7C:
                        self.entries.setdefault(t, set()).add('table')
                        work.append((t, m, x, ps))
                    else:
                        out |= self.call(ctx, t, m, x, 'table')
                for em, ex in out:
                    if (o, em, ex) not in self.shut:
                        work.append((nxt, em, ex, ps))
                continue
            elif op in (0x6C, 0xDC):
                self.calls.setdefault(o, set()).add(arg | 1 << 32)
                if o in self.through:       # its routines return to the caller, at the same widths
                    exits.add((m, x))
                continue
            elif op in (0x60, 0x6B, 0x40):
                if o in self.back:      # into code the routine made on the stack, and on from there
                    work += [(q, m, x, ps) for q in self.back[o]]
                else:
                    exits.add((m, x))
                continue
            work.append((nxt, m, x, ps))
        if not exits <= self.exits[ctx]:
            self.exits[ctx] |= exits
            for c in self.callers.get(ctx, ()):
                if c not in self.queue:
                    self.queue.append(c)

    def blame(self, ctx, target):
        """The last call before a bad end that came back at one of several
        widths: (call, m, x), or None."""
        e, m, x = ctx
        come, work, i = {}, [((e, m, x, ()), None, None)], 0
        while i < len(work):
            st, was, edge = work[i]
            i += 1
            if st in come:
                continue
            come[st] = was, edge
            o, m, x, ps = st
            if o == target:
                while st:
                    st, edge = come[st]
                    if edge:
                        return edge
                return None
            op = self.rom[o]
            if op in BAD or self.data[o]:
                continue
            n = length(op, m, x)
            mode, bank, nxt = OPS[op][1], o & ~0xFFFF, o + n
            arg = int.from_bytes(self.rom[o + 1:nxt], 'little')
            if op == 0xC2:
                m, x = (0 if arg & 0x20 else m), (0 if arg & 0x10 else x)
            elif op == 0xE2:
                m, x = (1 if arg & 0x20 else m), (1 if arg & 0x10 else x)
            elif op == 0x08:
                ps = (ps + ((m, x),))[-6:]
            elif op == 0x28 and ps:
                m, x = ps[-1]; ps = ps[:-1]
            if mode in ('rel', 'rell') and op != 0x62:
                w = 8 if mode == 'rel' else 16
                work.append(((bank | (nxt + (arg - (1 << w) if arg >> (w - 1) else arg)) & 0xFFFF, m, x, ps), st, None))
                if op in (0x80, 0x82):
                    continue
            elif op in (0x4C, 0x5C):
                t = (bank | arg) if op == 0x4C else R.off(arg)
                if t is not None:
                    work.append(((t, m, x, ps), st, None))
                continue
            elif op in (0x20, 0x22, 0xFC):
                ts = self.table(bank | arg) if op == 0xFC else [self.moved.get(o, (bank | arg) if op == 0x20 else R.off(arg))]
                ws = {w for t in ts if t is not None for w in self.exits.get((t, m, x), ())} or ({(m, x)} if None in ts else set())
                ws = {w for w in ws if (o,) + w not in self.shut}
                for em, ex in ws:
                    work.append(((nxt, em, ex, ps), st, (o, em, ex) if len(ws) > 1 else None))
                continue
            elif op == 0x7C:
                work += [((t, m, x, ps), st, None) for t in self.table(bank | arg)]
                continue
            elif op in (0x60, 0x6B, 0x40):
                if o in self.back:
                    work += [((q, m, x, ps), st, None) for q in self.back[o]]
                continue
            elif op in (0x6C, 0xDC):
                continue
            work.append(((nxt, m, x, ps), st, None))
        return None

    def cover(self):
        c = bytearray(len(self.rom))
        for o, fs in self.ins.items():
            for m, x in fs:
                for i in range(o, o + length(self.rom[o], m, x)):
                    c[i] = 1
        return c


def settled(ver, log=None):
    """The map with the widths settled: a routine entered at two widths, where
    one decodes into what is not code and the other does not, is not entered at
    the first (a path the game never takes with those widths); again until no
    routine is left to settle."""
    forbid, stops, shut = set(), set(), set()
    while True:
        mp = Map(ver, forbid, stops, shut)
        ks = sorted(mp.tables)      # a table ends where the next one starts
        if any(a + 2 * len(mp.tables[a]) > b for a, b in zip(ks, ks[1:])):
            stops |= set(ks)
            continue
        fixed = {r[ver] for r in rows('tables.csv')}
        new = {a + 2 * i for a, ts in mp.tables.items() if '%06X' % R.addr(a) not in fixed
               for i in range(1, len(ts)) if a + 2 * i in mp.ins} - stops
        if new:                     # and where known code starts
            stops |= new
            continue
        bad = {c for _, _, c in mp.bad}
        ctx = {}
        for k in mp.exits:
            ctx.setdefault(k[0], set()).add(k)
        new = {k for ks in ctx.values() if ks - bad for k in ks & bad}
        if log:
            log('round: %d bad contexts, %d settled' % (len(bad), len(new)))
        if new:
            forbid |= new
            continue
        new = {mp.blame(c, o) for o, _, c in mp.bad} - {None}
        if log:
            for o, m, x in sorted(new):
                log('the call at %06X does not come back with M%d X%d' % (R.addr(o), m, x))
        if not new:
            return mp
        shut |= new


def main():
    ver = sys.argv[1]
    mp = settled(ver, print)
    c = mp.cover()
    print('%s: %d code bytes, %d instructions, %d entries, %d tables, %d bad ends' % (
        ver, sum(c), len(mp.ins), len(mp.entries), len(mp.tables), len(mp.bad)))
    for b in range(33):
        n = sum(c[b << 16:(b + 1) << 16])
        if n:
            print('  %02X %6d' % (0xC0 + b, n))
    amb = [o for o, f in mp.ins.items() if len({length(mp.rom[o], m, x) for m, x in f}) > 1]
    print('both-width immediates: %d' % len(amb), ['%06X' % R.addr(o) for o in sorted(amb)[:12]])
    print('bad:', ['%06X<%06X:%d%d' % (R.addr(o), R.addr(e[0]), e[1], e[2]) for o, op, e in mp.bad[:20]])
    ind = sorted(o for o, t in mp.calls.items() if any(v >> 32 for v in t))
    print('to RAM or through pointers: %d' % len(ind), ' '.join('%06X:%s' % (R.addr(o), mp.rom[o:o + 4].hex()) for o in ind))
    if '--gaps' in sys.argv:
        for b in sorted({o >> 16 for o in mp.ins}):
            s = None
            for i in range(b << 16, (b + 1) << 16):
                if not c[i] and s is None:
                    s = i
                if s is not None and (c[i] or i & 0xFFFF == 0xFFFF):
                    if i - s >= 1:
                        print('gap %06X-%06X %5d %s' % (R.addr(s), R.addr(i - 1), i - s, mp.rom[s:min(i, s + 16)].hex(' ')))
                    s = None


if __name__ == '__main__':
    main()
