#!/usr/bin/env python3
"""analysis.py: what each routine is, taken from the code alone.

  routines    every entry the code map finds, and every place one routine
              jumps into another; a routine owns the bytes from its entry to
              the next entry
  data bank   the values DB can hold at each instruction (constants pushed
              and pulled into it are followed)
  stack       how deep a routine is at each instruction; a routine that pulls
              its caller's frame is marked
  inputs      the registers and flags a routine reads before it sets them
  outputs     of what a routine changes, what some caller reads after it

    analysis.py        writes build/som/analysis.pkl and prints a summary
"""
import collections, concurrent.futures, heapq, os, pickle, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rom as R, versions  # noqa: E402
from codemap import Map, rows  # noqa: E402,F401
from versions import Side  # noqa: E402,F401
from isa65816 import OPS  # noqa: E402

PKL = os.path.join(R.BUILD, 'analysis.pkl')
AL, AH, XL, XH, YL, YH, N, Z, C, V = (1 << i for i in range(10))
A, X, Y, NZ = AL | AH, XL | XH, YL | YH, N | Z
FLAGS = NZ | C | V
ALL = 1023
STORE = {'sta', 'stx', 'sty', 'stz'}
RMW = {'asl', 'lsr', 'rol', 'ror', 'inc', 'dec'}
FLAG = {'bpl': N, 'bmi': N, 'bvc': V, 'bvs': V, 'bcc': C, 'bcs': C, 'bne': Z, 'beq': Z}


def usedef(mn, mode, m, x, v):
    a = AL if m else A
    xx, yy = (XL if x else X), (YL if x else Y)
    u = d = 0
    if mode in ('dpx', 'absx', 'longx', 'dpxi', 'absxi'):
        u |= xx
    if mode in ('dpy', 'absy', 'dpiy', 'dpily', 'sriy'):
        u |= yy
    if mn in ('lda',):
        d |= a | NZ
    elif mn == 'ldx':
        d |= X | NZ
    elif mn == 'ldy':
        d |= Y | NZ
    elif mn == 'sta':
        u |= a
    elif mn == 'stx':
        u |= xx
    elif mn == 'sty':
        u |= yy
    elif mn in ('adc', 'sbc'):
        u |= a | C; d |= a | NZ | C | V
    elif mn in ('and', 'ora', 'eor'):
        u |= a; d |= a | NZ
    elif mn == 'cmp':
        u |= a; d |= NZ | C
    elif mn == 'cpx':
        u |= xx; d |= NZ | C
    elif mn == 'cpy':
        u |= yy; d |= NZ | C
    elif mn == 'bit':
        u |= a; d |= Z if mode == 'immm' else NZ | V
    elif mn in ('tsb', 'trb'):
        u |= a; d |= Z
    elif mn in RMW:
        d |= NZ
        if mode == 'acc':
            u |= a; d |= a
        if mn in ('rol', 'ror'):
            u |= C
        if mn not in ('inc', 'dec'):
            d |= C
    elif mn in ('inx', 'dex'):
        u |= xx; d |= xx | NZ
    elif mn in ('iny', 'dey'):
        u |= yy; d |= yy | NZ
    elif mn == 'tax':
        u |= AL if x else A; d |= X | NZ
    elif mn == 'tay':
        u |= AL if x else A; d |= Y | NZ
    elif mn == 'txa':
        u |= (XL if m or x else X); d |= a | NZ
    elif mn == 'tya':
        u |= (YL if m or x else Y); d |= a | NZ
    elif mn == 'txy':
        u |= xx; d |= Y | NZ
    elif mn == 'tyx':
        u |= yy; d |= X | NZ
    elif mn == 'xba':
        u |= A; d |= A | NZ
    elif mn in ('tdc', 'tsc'):
        d |= A | NZ
    elif mn in ('tcd', 'tcs'):
        u |= A
    elif mn == 'tsx':
        d |= X | NZ
    elif mn == 'txs':
        u |= xx
    elif mn == 'pha':
        u |= a
    elif mn == 'phx':
        u |= xx
    elif mn == 'phy':
        u |= yy
    elif mn == 'pla':
        d |= a | NZ
    elif mn == 'plx':
        d |= X | NZ
    elif mn == 'ply':
        d |= Y | NZ
    elif mn in ('plb', 'pld'):
        d |= NZ
    elif mn == 'plp':
        d |= NZ | C | V
    elif mn in ('clc', 'sec'):
        d |= C
    elif mn == 'clv':
        d |= V
    elif mn in FLAG:
        u |= FLAG[mn]
    elif mn in ('mvn', 'mvp'):
        u |= A | X | Y; d |= A | X | Y
    elif mn == 'rep':
        d |= (N if v & 0x80 else 0) | (Z if v & 2 else 0) | (C if v & 1 else 0) | (V if v & 0x40 else 0)
    elif mn == 'sep':
        d |= (N if v & 0x80 else 0) | (Z if v & 2 else 0) | (C if v & 1 else 0) | (V if v & 0x40 else 0)
        if v & 0x10:
            d |= XH | YH
    return u, d


MOVES = {'tax': (AL, AH, XL, XH), 'tay': (AL, AH, YL, YH), 'txa': (XL, XH, AL, AH), 'tya': (YL, YH, AL, AH),
         'txy': (XL, XH, YL, YH), 'tyx': (YL, YH, XL, XH)}


SUMS = {'and', 'ora', 'eor', 'adc', 'sbc'}


def moved(mn, m, x, after, mode='imp', v=0):
    """What a register move or a sum reads, byte by byte: only what is wanted
    after it. None: neither."""
    if mn in SUMS or mn in RMW and mode == 'acc':
        flags = NZ | (C if mn not in ('and', 'ora', 'eor', 'inc', 'dec') else 0) | (V if mn in ('adc', 'sbc') else 0)
        idx = usedef('lda', mode, m, x, v)[0]
        carry = C if mn in ('adc', 'sbc', 'rol', 'ror') else 0
        if m:
            return idx | (AL | carry if after & (AL | flags) else 0)
        u = 0
        if after & (AL | AH | flags):
            u = A | carry
            if mn in ('and', 'ora', 'eor'):     # no byte bears on the other
                u = (AL if after & (AL | NZ) else 0) | (AH if after & (AH | NZ) else 0)
                if mn == 'and' and mode == 'immm':
                    u &= ~((AH if not v >> 8 else 0) | (AL if not v & 255 else 0))
            elif mn in ('adc', 'sbc', 'asl', 'rol', 'inc', 'dec') and not after & (AH | flags):
                u = AL | carry if mn != 'asl' else AL
            elif mn == 'lsr' and not after & (AL | flags):
                u = AH
        return idx | u
    if mn == 'xba':     # the flags are those of the new low byte
        return (AH if after & (AL | NZ) else 0) | (AL if after & AH else 0)
    if mn not in MOVES:
        return None
    lo, hi, to, up = MOVES[mn]
    one = m if mn in ('txa', 'tya') else x
    u = lo if after & (to | NZ) else 0
    if not one and after & (up | NZ):
        u |= hi if not (x and hi in (XH, YH)) else 0
    return u


# D can point into the stack: routines from a compiler keep their locals there.
# Such a value is FRAME plus its distance from S at the routine's entry, where
# 0 is the last byte pushed for the call's return address, positive distances
# are what the caller had pushed, and negative ones the routine's own.
FRAME = 0x100000
FREE = 0x200000         # a value for D the code works out


def framed(k):
    return FRAME + 0x8000 + k


def distance(v):
    """The distance a value into the stack stands for, or None."""
    return v - FRAME - 0x8000 if v is not None and FRAME <= v < FREE else None


SIZE = {'php': 1, 'phb': 1, 'phk': 1, 'phd': 2, 'pea': 2, 'pei': 2, 'per': 2, 'plp': -1, 'plb': -1, 'pld': -2}


class Code:
    """One version's routines and what is known of them."""

    # The data bank and direct page a routine that nothing is seen to call runs with.
    HOME = {0x13: 0x00, 0x20: 0x7F}

    def home(self, e):
        return self.HOME.get(e >> 16, 0x7E), 0x0200 if 0x20000 <= e < 0x2A000 else 0

    def __init__(self, side, extra=()):
        self.extra = set(extra)
        self.side, self.rom, self.ins, self.map = side, side.rom, side.ins, side.map
        self.succ = {}      # instruction -> next instructions inside its routine
        self.call = {}      # call instruction -> targets
        self.flow()
        self.entries()
        self.widen()
        self.banks()
        self.formin = {}    # (routine, width form) -> what it reads
        self.deep = {}      # routine -> the caller's stack bytes it reads and writes
        self.stack()
        self.live()
        import stackpar
        self.deep = stackpar.find(self, stackpar.arguments()[self.side.ver])
        if self.deep:       # what is pushed for a callee to read there is read
            self.stack()
        while True:         # what the width forms read counts at their calls
            now = {k: f['in'] for k, f in self.forms.items()}
            if now == self.formin:
                break
            self.formin = now
            self.live()

    def text(self, o):
        n, m, x = self.ins[o]
        mn, mode = OPS[self.rom[o]]
        return mn, mode, self.side.operand(o)[1], n, m, x

    def pointed(self):
        """config/som/indirect.csv: jumps through a pointer in work RAM, and
        the routines each can reach: a table's, or every routine of the bank
        whose address the code takes."""
        out = {}
        for r in rows('indirect.csv'):
            if not r[self.side.ver]:
                continue
            o = int(r[self.side.ver], 16) - 0xC00000
            if r['targets'] == 'pointers':
                ts = sorted(e for e, how in self.map.entries.items() if 'pointer' in how and e in self.ins and e >> 16 == o >> 16)
            elif r['targets'].startswith('at '):
                ts = [int(t, 16) - 0xC00000 for t in r['targets'].split()[1:]]
            elif r['targets'].startswith('handlers'):
                kinds = set(r['targets'].split()[1:])
                ts = sorted({int(h[self.side.ver], 16) - 0xC00000 for h in rows('handlers.csv') if h[self.side.ver] and kinds & set(h['kinds'].split())})
            else:
                t = next(t for t in rows('tables.csv') if t['us'] == r['targets'])
                k = int(t[self.side.ver], 16) - 0xC00000
                ts = [q for i, q in enumerate(self.map.tables[k]) if i not in self.map.unused.get(k, ())]
            out[o] = list(dict.fromkeys(ts))
        return out

    def flow(self):
        ind = self.indirect = self.pointed()
        # jumps to any of the actors' routines: each of those starts afresh
        # (what they take from it and what they hand back is in the table).
        mask = lambda s: sum({'A': A, 'X': X, 'Y': Y, 'c': C}[k] for w in s.split() for k in w.split(':')[0])
        self.wide = {int(r[self.side.ver], 16) - 0xC00000: (mask(r['takes']), mask(r['gives'])) for r in rows('indirect.csv')
                     if r[self.side.ver] and r['targets'].startswith('handlers')}
        # A:BA in the table: only the routines of kind BA hand back A.
        self.mute = {}
        for r in rows('indirect.csv'):
            for w in r['gives'].split() if r[self.side.ver] else ():
                if ':' not in w:
                    continue
                some = {int(h[self.side.ver], 16) - 0xC00000 for h in rows('handlers.csv') if h[self.side.ver] and w.split(':')[1] in h['kinds'].split()}
                o = int(r[self.side.ver], 16) - 0xC00000
                for t in self.indirect[o]:
                    if t not in some:
                        self.mute[o, t] = self.mute.get((o, t), 0) | mask(w)
        for o, (n, m, x) in self.ins.items():
            mn, mode, v, *_ = self.text(o)
            nxt, s, c = o + n, [], []
            if mn in ('rts', 'rtl', 'rti'):
                s = list(self.map.back.get(o, ()))      # into code made on the stack, and on from there
                c = ind.get(o, ())                      # or a call through a pushed pointer
            elif mn in ('bra', 'brl'):
                s = [v]
            elif mode == 'rel':
                s = [nxt, v]
            elif o in ind:
                s = ind[o] if o not in self.wide else []
            elif mn in ('jmp', 'jml'):
                s = [q for q in self.map.calls.get(o, ()) if not q >> 32]
            elif mn in ('jsr', 'jsl'):
                c = [q for q in self.map.calls.get(o, ()) if not q >> 32]
                s = [nxt]
            else:
                s = [nxt]
            self.succ[o] = [q for q in s if q in self.ins]
            if c or mn in ('jsr', 'jsl'):
                self.call[o] = [q for q in c if q in self.ins]

    def entries(self):
        ent = {o for o in self.map.entries if o in self.ins} | {o for o in self.extra if o in self.ins}
        for ts in self.call.values():
            ent.update(ts)
        while True:
            order = sorted(ent)
            own, cur, i = {}, None, 0
            for o in self.side.list:
                while i < len(order) and order[i] <= o:
                    cur = order[i]; i += 1
                own[o] = cur
            new = set()
            for o, ss in self.succ.items():
                for t in ss:
                    if own[t] != own[o] and t not in ent and t != o + self.ins[o][0]:
                        new.add(t)
                    elif own[t] != own[o] and t not in ent:
                        new.add(t)
            # code after data starts its own routine
            if not new:
                break
            ent |= new
        self.own, self.entry = own, sorted(ent)
        self.body = collections.defaultdict(list)
        for o in self.side.list:
            self.body[own[o]].append(o)
        self.callers = collections.defaultdict(set)
        for o, ts in self.call.items():
            for t in ts:
                self.callers[t].add(o)
        self.jumps = collections.defaultdict(set)
        for o, ts in self.succ.items():
            for t in ts:
                if self.own[t] != self.own[o] or t == self.own[t] and t in ent and t != self.own[o]:
                    self.jumps[t].add(o)

    def widen(self):
        """config/som/wide_index.csv: routines entered with 8-bit and with
        16-bit index registers that do the same with both; taken as 16-bit, so
        that nothing of what they hand on is lost."""
        for r in rows('wide_index.csv'):
            e = int(r['routine'], 16) - 0xC00000
            e = e if self.side.ver == 'us' else self.side.pair.get(e)
            for o in self.body.get(e, ()):
                n, m, x = self.ins[o]
                if x and (m, 0) in self.map.ins[o] and OPS[self.rom[o]][1] != 'immx':
                    self.ins[o] = n, m, 0

    def banks(self):
        """DB and D at each instruction, as the sets of values that reach it.
        Constants are followed through A, X, Y and the stack, and so is the
        stack pointer itself (see FRAME). self.sp: how many bytes a routine
        has pushed by then."""
        self.db, self.dp = collections.defaultdict(set), collections.defaultdict(set)
        self.sp = collections.defaultdict(set)
        seen, work = set(), []
        exits, wait = collections.defaultdict(set), collections.defaultdict(set)

        many = collections.Counter()
        self._seen = seen

        def push(st):
            if st not in seen:
                k = st[0], st[9]
                many[k] += 1
                if many[k] > 60:        # a loop that keeps making new values: let them go
                    st = st[:3] + (None, None, None, (), st[7] if many[k] < 90 else None) + st[8:]
                    if st in seen:
                        return
                seen.add(st); work.append(st)

        def start(e):
            h, d = self.home(e)
            if e in named and e >> 16 == 2:     # the actors' routines, wherever they lie
                d = 0x0200
            push((e, h, d, None, None, None, (), 0, 0, (e, h, d)))
        named = {t for o in self.wide for t in self.indirect[o]}
        for e in self.entry:
            if not self.callers.get(e) and not self.jumps.get(e) or e in named:
                start(e)

        def off(v, k):
            return v if distance(v) is None or v == FRAME else v + k
        def gives(was, d, t):       # the D a call comes back with: a frame is always given back as it was
            return was if distance(was) is not None or distance(d) is not None or d == FREE and len(self.body[t]) > 9 else d
        self.heir = self.heirs()
        heirs = {t for t in self.heir if self.compiled(t)}

        while True:
            while work:
                o, db, d, a, xr, yr, sk, sp, base, ctx = work.pop()
                self.db[o].add(db)
                self.dp[o].add(off(d, base))
                self.sp[o].add(sp - base if sp is not None else None)
                mn, mode, v, n, m, x = self.text(o)

                def two(r, one):
                    if r is None:
                        return (None,) if one else (None, None)
                    return (r & 255,) if one else (r >> 8, r & 255)

                def pull(k):
                    nonlocal sk
                    b = sk[-k:] if len(sk) >= k else (None,) * k
                    sk = sk[:-k]
                    if None in b:
                        return None
                    return b[0] if k == 1 else b[0] << 8 | b[1]
                if sp is not None:
                    q = SIZE.get(mn)
                    if q is None:
                        q = {'pha': 2 - m, 'phx': 2 - x, 'phy': 2 - x, 'pla': m - 2, 'plx': x - 2, 'ply': x - 2}.get(mn, 0)
                    sp += q
                    if not -64 < sp < 2048:
                        sp = None
                if mn == 'lda' and mode == 'immm':
                    a = v if not m else v if a is None else a & 0xFF00 | v
                elif mn == 'ldx' and mode == 'immx':
                    xr = v
                elif mn == 'ldy' and mode == 'immx':
                    yr = v
                elif mn == 'tdc':
                    a = d
                elif mn == 'tsc':
                    a = framed(-sp) if sp is not None else None
                elif mn == 'tsx':
                    xr = framed(-sp) if sp is not None and not x else None
                elif mn in ('tcs', 'txs'):
                    q = distance(a if mn == 'tcs' else xr)
                    was, sp = sp, -q if q is not None else None
                    if sp is not None and was is not None:
                        sk = sk + (None,) * (sp - was) if sp > was else sk[:len(sk) - (was - sp)] if was - sp <= len(sk) else ()
                    else:
                        sk = ()
                elif mn in ('sbc', 'adc') and mode == 'immm' and not m and distance(a) is not None:
                    a += v if mn == 'adc' else -v       # SEC and CLC always stand before these
                elif mn in ('inc', 'dec') and mode == 'acc' and not m and distance(a) is not None:
                    a += 1 if mn == 'inc' else -1
                elif mn == 'txa':
                    a = xr
                elif mn == 'tya':
                    a = yr
                elif mn == 'tax':
                    xr = a
                elif mn == 'tay':
                    yr = a
                elif mn == 'xba':
                    a = (a & 0xFF) << 8 | a >> 8 if a is not None and a < 0x10000 else None
                elif mn == 'pha':
                    sk += two(a, m)
                elif mn == 'phx':
                    sk += two(xr, x)
                elif mn == 'phy':
                    sk += two(yr, x)
                elif mn == 'pea':
                    sk += (v >> 8, v & 255)
                elif mn == 'phk':
                    sk += (R.bank(o),)
                elif mn == 'phb':
                    sk += (db,)
                elif mn == 'phd':
                    sk += (d >> 8, d & 255)
                elif mn == 'php':
                    sk += (None,)
                elif mn in ('pei', 'per'):
                    sk += (None, None)
                elif mn == 'plb':
                    q = pull(1)
                    db = q if q is not None else ctx[1] if ctx[1] is None or ctx[1] < 0x80 else self.home(ctx[0])[0]
                elif mn == 'pld':
                    q = pull(2)
                    d = ctx[2] if q is None or q in (0x7E, 0x7E00, 0x7E7E) else q      # (a bank byte is not a D)
                elif mn == 'tcd':
                    d = FREE if a is None else a
                elif mn == 'pla':
                    a = pull(1 if m else 2)
                elif mn == 'plx':
                    xr = pull(1 if x else 2)
                elif mn == 'ply':
                    yr = pull(1 if x else 2)
                elif mn == 'plp':
                    pull(1)
                elif mn in ('mvn', 'mvp'):
                    db, a, xr, yr = v & 255, 0xFFFF, None, None
                else:
                    if mode in ('sr', 'dp') and mn in ('sta', 'stz', 'stx', 'sty'):     # a byte of the stack written where it lies
                        at = v if mode == 'sr' else None
                        if mode == 'dp' and distance(d) is not None and sp is not None:
                            at = v + distance(d) + sp
                        if at:
                            one = m if mn in ('sta', 'stz') else x
                            for i in range(at, at + (1 if one else 2)):
                                if 0 < i <= len(sk):
                                    sk = sk[:len(sk) - i] + (None,) + sk[len(sk) - i + 1:]
                    k = usedef(mn, mode, m, x, v)[1]
                    a = None if k & A else a
                    xr = None if k & X and mn != 'sep' else xr
                    yr = None if k & Y and mn != 'sep' else yr
                sk = sk[-80:]
                if self.call.get(o):        # the caller goes on with the banks the callee leaves
                    if mn == 'rts':             # the pushed pointer and return address are gone by then
                        sk, sp = sk[:-4], sp - 4 if sp is not None else None
                    far = (3 if mn == 'jsl' else 2) + (sp if sp is not None else 0)
                    for t in self.call[o]:
                        # a frame the callee does not look into is any frame to it
                        dd = d if distance(d) is None else off(d, far) if sp is not None and t in heirs and distance(d) + far < 512 else FRAME
                        if dd == FRAME and not self.compiled(t):
                            dd = self.home(t)[1]
                        k = (t, db, dd)
                        push((t, db, dd, None, None, None, (), 0, 0, k))
                        for nx in self.succ[o]:
                            wait[k].add((nx, sk, sp, far, d, base, ctx))
                            for db2, d2, sp2 in exits[k]:
                                push((nx, db2, gives(d, d2, t), None, None, None, sk[:len(sk) + sp2] if sp2 < 0 else sk, sp + sp2 if sp is not None else None, base, ctx))
                    continue
                if o in self.call:
                    a = xr = yr = None
                if mn in ('rts', 'rtl') and not self.succ[o] or o in self.wide:
                    z = sp if sp is not None and -32 < sp < 0 and not self.compiled(ctx[0]) else 0
                    if (db, d, z) not in exits[ctx]:
                        exits[ctx].add((db, d, z))
                        for nx, sk2, s2, far, d0, b2, c2 in wait[ctx]:
                            push((nx, db, gives(d0, d, ctx[0]), None, None, None, sk2[:len(sk2) + z] if z else sk2, s2 + z if s2 is not None else None, b2, c2))
                if o in self.wide:
                    continue
                for t in self.succ[o]:      # a routine jumped or run into counts from S as it is then
                    if mn in ('rts', 'rtl'):
                        z = self.map.pops[o, t]
                        push((t, db, d, None, None, None, sk[:-z], sp - z if sp is not None else None, base, ctx))
                        continue
                    push((t, db, d, a, xr, yr, sk, sp, base if self.own[t] == self.own[o] else sp or 0, ctx))
            # after a call that was never seen to return
            for (t0, db, d), ws in list(wait.items()):
                if not exits[t0, db, d]:
                    for nx, sk, sp, far, d0, base, ctx in ws:
                        if nx not in self.db:
                            push((nx, db, d0, None, None, None, sk, sp, base, ctx))
            if work:
                continue
            left = [e for e in self.entry if e not in self.db]
            if not left:
                break
            for e in left:
                start(e)

    @staticmethod
    def compiled(e):
        """The parts of the game a compiler wrote: their routines keep locals in the stack."""
        b, a = e >> 16, e & 0xFFFF
        return b in (0x0F, 0x13, 0x1C, 0x20) or b == 1 and a < 0x8000

    def stack_in_a(self, exits):
        """The parts of A that are only a piece of the stack pointer when a
        routine returns, as every routine leaves it that frees its variables
        by TSC, ADC, TCS: nobody can want them. By exit, and by routine."""
        rest = {e: A if exits[e] else 0 for e in self.entry}
        first = {e for e in self.entry if self.callers.get(e) or not self.jumps.get(e)}
        while True:
            g, work = {}, []
            for e in first:
                g[e] = 0
                work.append(e)
            while work:
                o = work.pop()
                mn, mode, v, n, m, x = self.text(o)
                k = g[o]
                if mn == 'tsc' or mn == 'tdc' and any(distance(d) is not None for d in self.dp.get(o, ())):
                    k = A
                elif mn == 'xba':
                    k = (AL if k & AH else 0) | (AH if k & AL else 0)
                elif mn in ('adc', 'sbc') and k & AL:
                    pass
                elif self.call.get(o):
                    q = A
                    for t in self.call[o]:
                        q &= k if self.keeps[t] & A == A else rest[t]
                    k = q
                elif o in self.call or o in self.wide:
                    k = 0
                else:
                    k &= ~usedef(mn, mode, m, x, v)[1]
                for t in self.succ[o]:
                    new = g[t] & k if t in g else k
                    if g.get(t) != new:
                        g[t] = new
                        work.append(t)
            new = {}
            for e in self.entry:
                k = A if exits[e] else 0
                for q in exits[e]:
                    k &= g.get(q, 0)
                new[e] = k
            if new == rest:
                return {q: g.get(q, 0) for qs in exits.values() for q in qs}, rest
            rest = new

    def heirs(self):
        """The routines that use the direct page they are given."""
        out, calls = set(), collections.defaultdict(set)
        for e in self.entry:
            seen, work = set(), [(e, False, False)]
            while work:
                st = work.pop()
                if st in seen:
                    continue
                seen.add(st)
                o, mine, pushed = st        # pushed: a value for D lies on the stack
                mn, mode = OPS[self.rom[o]]
                if not mine and (mode.startswith('dp') or mn == 'tdc'):
                    out.add(e)
                if not mine:
                    calls[e].update(self.call.get(o, ()))
                mine = True if mn == 'tcd' else pushed if mn == 'pld' else mine
                work += [(t, mine, mn in ('pha', 'phx', 'phy', 'pea')) for t in self.succ[o]]
        while True:
            new = {e for e, ts in calls.items() if e not in out and ts & out}
            if not new:
                return out
            out |= new

    def depth(self, o):
        """How many bytes the routine has pushed when it comes to o, or None."""
        s = {q for q in self.sp.get(o, ()) if q is not None}
        return next(iter(s)) if len(s) == 1 else None

    def pages(self, o):
        """The direct pages, not in the stack, an instruction runs with."""
        return {d for d in self.dp.get(o, ()) if distance(d) is None and d != FRAME}

    def frame(self, o):
        """The distances from S at the routine's entry of what a direct page or
        stack operand names; empty when it is not in the stack."""
        mn, mode, v, n, m, x = self.text(o)
        if mode in ('sr', 'sriy'):
            ks = {v - s for s in self.sp.get(o, ()) if s is not None}
            if len(ks) > 3 and min(ks) <= 0:    # a loop that pushes or pulls: only its own bytes
                ks = {k for k in ks if k <= 0}
            return ks
        if mode.startswith('dp'):
            return {v + distance(d) for d in self.dp.get(o, ()) if distance(d) is not None and d != FRAME}
        return set()

    def stack(self):
        """The stack inside each routine: which pull takes what which push
        saved, the pulls that reach below the routine's own frame (its
        caller's), and the registers a routine hands back as it got them."""
        self.pulls = collections.defaultdict(set)
        self.match = collections.defaultdict(set)       # push -> pulls
        self.peek = set()       # pushes read where they lie (LDA $01,S)
        import forms, stackpar
        if not hasattr(self, 'form'):
            forms.find(self)
        args = stackpar.arguments()[self.side.ver]
        self.keeps = dict.fromkeys(self.entry, ALL)
        REG = {'pha': (AH, AL), 'phx': (XH, XL), 'phy': (YH, YL), 'pla': (AH, AL), 'plx': (XH, XL), 'ply': (YH, YL)}
        other = {'php': 1, 'phb': 1, 'phk': 1, 'phd': 2, 'pea': 2, 'pei': 2, 'per': 2}
        opull = {'plp': 1, 'plb': 1, 'pld': 2}
        users = collections.defaultdict(set)
        for e in self.entry:
            seen, work = set(), [e]
            while work:
                o = work.pop()
                if o in seen:
                    continue
                seen.add(o)
                work += self.succ[o]
                for t in self.call.get(o, ()):
                    users[t].add(e)
        # Called routines first, so that most are walked once.
        calls = collections.defaultdict(set)
        for t, es in users.items():
            for e in es:
                calls[e].add(t)
        rank, mark = {}, set()
        for r in self.entry:
            work = [(r, False)]
            while work:
                e, done = work.pop()
                if done:
                    rank[e] = len(rank)
                elif e not in mark:
                    mark.add(e)
                    work.append((e, True))
                    work += [(t, False) for t in calls[e] if t not in mark]
        heap = sorted((rank[e], e) for e in self.entry)
        queued = set(self.entry)
        while heap:
            _, e = heapq.heappop(heap)
            queued.discard(e)
            keep, seen, work, broken = ALL, set(), [(e, ALL, ())], False
            pulls = set()
            while work:
                st = work.pop()
                if st in seen:
                    continue
                if len(seen) > (2500 if e >> 16 != 5 else 60000):
                    broken = True
                    break
                seen.add(st)
                o, same, sk = st
                mn, mode, v, n, m, x = self.text(o)
                if mn in ('pha', 'phx', 'phy'):
                    hi, lo = REG[mn]
                    one = m if mn == 'pha' else x
                    sk += ((o, lo if same & lo else 0),) if one else ((o, hi if same & hi else 0), (o, lo if same & lo else 0))
                elif mn == 'php':
                    sk += ((o, same & FLAGS),)
                elif mn in other:
                    sk += ((o, 0),) * other[mn]
                elif mn in opull or mn in ('pla', 'plx', 'ply'):
                    k = opull.get(mn) or (1 if (m if mn == 'pla' else x) else 2)
                    if len(sk) < k:
                        pulls.add(o)
                        got = ((None, 0),) * k
                        sk = ()
                    else:
                        got, sk = sk[-k:], sk[:-k]
                    for q, _ in got:
                        if q is not None:
                            self.match[q].add(o)
                    if mn in REG:
                        hi, lo = REG[mn]
                        same &= ~(lo if k == 1 else hi | lo) & ~NZ
                        if got[-1][1] == lo:
                            same |= lo
                        if k == 2 and got[0][1] == hi:
                            same |= hi
                    elif mn == 'plp':
                        q, was = got[-1]
                        same = same & ~FLAGS | (was if q is not None and self.rom[q] == 0x08 else 0)
                else:
                    k = usedef(mn, mode, m, x, v)[1]
                    # 8-bit index registers have no high byte to lose
                    same &= ~(k & ~(XH | YH) if x and mn != 'sep' else k)
                    if mn == 'tcs' or mn == 'txs':
                        to = self.depth(self.succ[o][0]) if self.succ[o] else None
                        sk = () if to is None or to < 0 else sk[:to] + ((None, 0),) * (to - len(sk))
                    for k in self.frame(o):
                        one = mode == 'dp' and (x if mn in ('ldx', 'ldy', 'stx', 'sty', 'cpx', 'cpy') else m) or mode == 'sr' and m
                        for i in range(k, k + (1 if one else 3 if mode in ('dpil', 'dpily') else 2)):
                            if -len(sk) < i <= 0:
                                if mn in STORE:
                                    sk = sk[:-i] + ((sk[-i][0], 0),) + sk[-i + 1:]
                                elif sk[-i][0] is not None:
                                    self.peek.add(sk[-i][0])
                if o in self.call:
                    k = ALL if self.call[o] else 0
                    for t in self.call[o]:
                        k &= forms.kept(self.keeps[t], self.form.get((o, t)))
                        got, put = self.deep.get(t, ({}, {}))
                        far = 3 if mn == 'jsl' else 2
                        for q, z in [(q, z) for q, z in got.items()]:
                            for i in range(q - far, q - far + z):
                                if 0 < i <= len(sk) and sk[-i][0] is not None:
                                    self.peek.add(sk[-i][0])
                        for q in put:
                            if 0 < q - far <= len(sk):
                                i = len(sk) - (q - far)
                                sk = sk[:i] + ((sk[i][0], 0),) + sk[i + 1:]
                        if t in args:
                            sk = sk[:max(0, len(sk) - args[t])]
                    same &= k
                if o in self.wide:
                    keep = 0
                    continue
                if not self.succ[o] and mn in ('rts', 'rtl'):
                    keep &= same
                for t in self.succ[o]:
                    work.append((t, same, sk))
            if broken:
                keep = 0
            if pulls and not self.jumps.get(e):
                self.pulls[e] = pulls
            if self.callers.get(e):
                self.pulls[e] = pulls
            if not self.pulls[e]:
                del self.pulls[e]
            if keep != self.keeps[e]:
                self.keeps[e] &= keep
                for q in users[e] - queued:
                    queued.add(q)
                    heapq.heappush(heap, (rank[q], q))

    def live(self):
        """Backwards over the whole program: live registers before and after."""
        import forms, stackpar
        forms.find(self)
        args = stackpar.arguments()[self.side.ver]

        def keep(o, t):
            """What t hands back untouched when o calls it: entered wide, the
            whole of a register it saves and restores."""
            return forms.kept(self.keeps[t], self.form.get((o, t)))

        def wide(o, t, k):
            w = self.form.get((o, t))
            if w and (t, w) in self.formin:     # known from the pass before
                return self.formin[t, w]
            return widen(o, t, k)

        def widen(o, t, k):
            w = self.form.get((o, t))
            return k if not w else k | (AH if k & AL and not w[0] else 0) | (0 if w[1] else (XH if k & XL else 0) | (YH if k & YL else 0))
        uses, defs = {}, {}
        for o in self.ins:
            mn, mode, v, n, m, x = self.text(o)
            uses[o], defs[o] = usedef(mn, mode, m, x, v)
            if o in self.match and o not in self.peek:  # a push reads its register only if its pull's is wanted
                uses[o] = 0
        kind = {o: self.text(o) for o in self.ins}
        move = {o for o, t in kind.items() if t[0] in MOVES or t[0] == 'xba' or t[0] in SUMS or t[0] in RMW and t[1] == 'acc'}
        reads = lambda o, wanted: moved(kind[o][0], kind[o][4], kind[o][5], wanted, kind[o][1], kind[o][2])
        pred = collections.defaultdict(set)
        for o, ss in self.succ.items():
            for t in ss:
                pred[t].add(o)
        # What a call certainly sets, and may change (to a fixed point).
        order = list(reversed(self.side.list))
        saved = {o: usedef(*(lambda t: (t[0], t[1], t[4], t[5], t[2]))(self.text(o)))[0] for o in self.match}
        php = {o for o in self.match if self.rom[o] == 0x08}
        pulled = {p: defs[p] & ~NZ for ps in self.match.values() for p in ps}
        # With 8-bit index registers their high bytes are 0, whatever was there.
        none = {o: XH | YH if self.text(o)[5] else 0 for o in self.ins}

        def pushed(o, wanted):
            """What a push reads: its register if a pull's is wanted, of the
            flags the ones wanted after the PLP."""
            if o in php:
                k = 0
                for p in self.match[o]:
                    if self.rom[p] == 0x28:
                        k |= wanted.get(p, 0) & FLAGS
                return k
            if self.rom[o] in (0x48, 0xDA, 0x5A) and any(self.rom[p] == 0xAB for p in self.match[o]):
                return saved[o]         # a register pulled as the data bank
            return saved[o] if any(wanted.get(p, 0) & (pulled[p] | (NZ if self.rom[p] in (0x68, 0xFA, 0x7A) else 0)) for p in self.match[o]) else 0
        may = {e: 0 for e in self.entry}
        reach = {}
        ch = True
        for e in self.entry:
            seen, work = set(), [e]
            while work:
                o = work.pop()
                if o in seen:
                    continue
                seen.add(o)
                work += self.succ[o]
            reach[e] = seen
        while ch:
            ch = False
            for e in self.entry:
                v = may[e]
                for o in reach[e]:
                    v |= defs[o]
                    for t in self.indirect[o] if o in self.wide else ():
                        v |= may[t] & self.wide[o][1]
                    for t in self.call.get(o, ()):
                        v |= may[t]
                if v != may[e]:
                    may[e] = v; ch = True
        must = {e: ALL for e in self.entry}
        out_must = {o: ALL for o in self.ins}   # set on every path from o to the exit
        ch = True
        while ch:
            ch = False
            for o in order:
                s = self.succ[o]
                v = ALL if s else 0
                for t in s:
                    v &= out_must[t]
                v |= defs[o]
                if o in self.wide:
                    v |= self.wide[o][1]
                if o in self.call:
                    k = ALL if self.call[o] else 0
                    for t in self.call[o]:
                        k &= must[t] & ~self.keeps[t]
                    v |= k
                if v != out_must[o]:
                    out_must[o] = v; ch = True
            for e in self.entry:
                if must[e] != out_must[e]:
                    must[e] = out_must[e]; ch = True
        # Inputs. bare[] is what is read whatever becomes of the results;
        # dep[b][] what goes into the result byte or flag b at the way out. A
        # call reads, besides bare[], only what goes into the results its
        # caller wants, so nothing is charged for a result nobody uses.
        kill = {}
        for o in order:
            if self.call.get(o):
                k = ALL
                for t in self.call[o]:
                    k &= must[t] & ~keep(o, t)
                kill[o] = k
        bits = [1 << i for i in range(ALL.bit_length()) if ALL >> i & 1]
        bare = dict.fromkeys(self.ins, 0)
        dep = {b: dict.fromkeys(self.ins, 0) for b in bits}

        def goes(t, wanted):
            u = 0
            for b in bits:
                if wanted & b:
                    u |= dep[b][t]
            return u
        def herd(o, wanted, all_of_it):
            """What the routines a jump can reach read between them."""
            k = o, wanted, all_of_it
            if k not in once:
                once[k] = 0
                for t in self.indirect[o]:
                    once[k] |= goes(t, wanted) | (bare[t] if all_of_it else 0)
            return once[k]
        for b in [None] + bits + [None]:
            now = bare if b is None else dep[b]
            want = {}
            ch = True
            while ch:
                ch = False
                once = {}
                for o in order:
                    ss = self.succ[o]
                    af = 0 if ss or b is None else b
                    for t in ss:
                        af |= now[t] if (o, t) not in self.form else wide(o, t, now[t]) if b is None else widen(o, t, now[t])
                    bf = af
                    if o in kill:
                        bf = af & ~kill[o]
                        for t in self.call[o]:
                            u = goes(t, af)
                            if b is None:
                                u = wide(o, t, bare[t] | u)
                            bf |= u if b is None else widen(o, t, u)
                    if o in self.wide:
                        gets, gives = self.wide[o]
                        bf = af & ~gives
                        bf |= herd(o, af & gives, b is None) & gets
                    want[o] = af
                    if o in move:
                        bf = (bf & ~defs[o]) | (reads(o, af) if af or b is None else 0)
                    else:
                        bf = (bf & ~defs[o]) | (uses[o] if b is None else 0)
                    if o in saved:
                        bf |= pushed(o, want)
                    bf &= ~none[o]
                    if bf & ~now[o]:
                        now[o] |= bf; ch = True

        def reading(o, t, af):
            return wide(o, t, bare[t] | goes(t, af))
        self.goes = lambda t, wanted: bare[t] | goes(t, wanted)
        before, after = dict.fromkeys(self.ins, 0), dict.fromkeys(self.ins, 0)
        liveout = dict.fromkeys(self.entry, 0)
        exits = collections.defaultdict(set)
        for e in self.entry:
            for o in reach[e]:
                if not self.succ[o] and (OPS[self.rom[o]][0] in ('rts', 'rtl') or o in self.wide):
                    exits[e].add(o)
        exitlive = dict.fromkeys(self.ins, 0)
        # The ways out that go past the caller, of those that hand results on there.
        some = {int(r['routine'], 16) - 0xC00000 for r in rows('drop_results.csv')}
        some = some if self.side.ver == 'us' else {self.side.pair.get(e) for e in some}
        past = {e: dropped(self, e) if e in some else () for e in self.entry}
        junk, waste = self.stack_in_a(exits)
        ch = True
        while ch:
            ch = False
            for o in order:
                s = self.succ[o]
                af = exitlive[o] & ~junk.get(o, 0)
                for t in s:
                    af |= wide(o, t, before[t])
                bf = af
                if o in self.call:
                    ts = self.call[o]
                    if ts:
                        k, u = ALL, 0
                        for t in ts:
                            up = sum_of(exitlive[q] for q in exits[self.own[o]]) if past[t] else 0     # what its caller's caller wants
                            k &= must[t] & ~keep(o, t); u |= reading(o, t, af | up)
                            for q in past[t]:
                                if up & ~exitlive[q]:
                                    exitlive[q] |= up; ch = True
                            w = liveout[t] | (af & ~(keep(o, t) & ~self.keeps[t])) | up
                            if w != liveout[t]:
                                liveout[t] = w; ch = True
                                for q in exits[t]:
                                    exitlive[q] |= w
                        bf = (af & ~k) | (u)
                if o in self.wide:
                    gets, gives = self.wide[o]
                    bf = af & ~gives
                    bf |= herd(o, af & gives, True) & gets
                    for t in self.indirect[o]:
                        w = liveout[t] | af & gives & ~self.mute.get((o, t), 0)
                        if w != liveout[t]:
                            liveout[t] = w; ch = True
                            for q in exits[t]:
                                exitlive[q] |= w
                bf = (bf & ~defs[o]) | (reads(o, af) if o in move else uses[o])
                if o in saved:
                    bf |= pushed(o, after)
                bf &= ~none[o]
                if bf != before[o] or af != after[o]:
                    before[o], after[o] = bf, af
                    ch = True
        # A routine jumped into passes its jumper's caller's needs on (exitlive).
        self.may, self.must, self.before, self.after, self.liveout = may, must, before, after, {}
        # What a routine jumped into must hand back is what its jumpers must.
        want = dict(liveout)
        into = {e: {self.own[o] for o in self.jumps.get(e, ())} - {e} for e in self.entry}
        work = list(self.entry)
        onto = collections.defaultdict(set)
        for e, js in into.items():
            for j in js:
                onto[j].add(e)
        while work:
            j = work.pop()
            for e in onto[j]:
                k = want[j] & ~self.keeps[j]        # what the jumper has as it got it, it hands back itself
                if k & ~want[e]:
                    want[e] |= k
                    work.append(e)
        for e in self.entry:
            self.liveout[e] = want[e] & may[e] & ~self.keeps[e] & ~waste.get(e, 0)
            if e in args:       # it goes out with its own return address in A
                self.liveout[e] &= ~A
        self.reach = reach
        self.input = {e: self.goes(e, self.liveout[e]) for e in self.entry}
        self.bare = {e: self.goes(e, 0) for e in self.entry}     # used whatever becomes of the results
        forms.masks(self, usedef, ALL, NZ, moved)
        del self.goes


def sum_of(masks):
    k = 0
    for m in masks:
        k |= m
    return k


def dropped(c, e):
    """The ways out of a called routine that have pulled its return address."""
    return {w[3] for w in under(c, e, where=True) if len(w[1]) and sum(pull_size(c, o) for o in w[1]) >= 2}


def pull_size(c, o):
    mn, mode, v, n, m, x = c.text(o)
    return {'plp': 1, 'plb': 1, 'pld': 2}.get(mn) or (2 - m if mn == 'pla' else 2 - x)


def under(c, e, bugs=(), where=False):
    """What a routine pulls from below its own frame: the pulls, in order, of
    each way out, with the instruction each way ends in."""
    res, seen, work = set(), set(), [(e, 0, ())]
    while work:
        st = work.pop()
        if st in seen or len(seen) > 3000:
            continue
        seen.add(st)
        o, dep, pul = st
        mn, mode, v, n, m, x = c.text(o)
        k = SIZE.get(mn)
        if mn in ('tcs', 'txs') and c.succ[o]:
            to = c.depth(c.succ[o][0])
            k = (to if to is not None and to >= 0 else 0) - dep
            for t in c.succ[o]:
                work.append((t, dep + k, pul))
            continue
        if k is None:
            k = {'pha': 2 - m, 'phx': 2 - x, 'phy': 2 - x, 'pla': m - 2, 'plx': x - 2, 'ply': x - 2}.get(mn, 0)
        if o in bugs and dep + k < 0:
            pass
        elif k < 0 and dep + k < 0:
            pul += (o,)
        else:
            dep += k
        if o in c.wide:
            res.add(('rts', pul, dep) + ((o,) if where else ()))
            continue
        if not c.succ[o]:
            res.add((mn, pul, dep) + ((o,) if where else ()))
        for t in c.succ[o]:
            work.append((t, dep, pul))
    return res


def shape(mask, m=None):
    """The registers of a mask, as (name, C type) in order."""
    out = []
    if mask & AH:
        out.append(('a', 'u16'))
    elif mask & AL:
        out.append(('a', 'u8'))
    for lo, hi, n in ((XL, XH, 'x'), (YL, YH, 'y')):
        if mask & hi:
            out.append((n, 'u16'))
        elif mask & lo:
            out.append((n, 'u8'))
    for b, n in ((C, 'c'), (Z, 'z'), (N, 'n'), (V, 'v')):
        if mask & b:
            out.append((n, 'bool'))
    return out


def load():
    return pickle.load(open(PKL, 'rb'))


def main():
    d = versions.load()
    pair = d['pair']
    d['jp'].pair = pair
    back = {b: a for a, b in pair.items()}
    ex = concurrent.futures.ProcessPoolExecutor(2)
    cut = {int(r['us'], 16) - 0xC00000 for r in rows('divisions.csv')}
    us, jp = ex.map(Code, (d['us'], d['jp']), (cut, {pair[o] for o in cut if o in pair}))
    while True:     # an entry of one version is an entry of the other
        eu = {back[e] for e in jp.entry if e in back} - set(us.entry)
        ej = {pair[e] for e in us.entry if e in pair} - set(jp.entry)
        if not eu and not ej:
            break
        us, jp = ex.map(Code, (d['us'], d['jp']), (us.extra | eu, jp.extra | ej))
    pickle.dump({'us': us, 'jp': jp, 'pair': d['pair'], 'votes': d['votes']}, open(PKL, 'wb'))
    for c in (us, jp):
        sz = {e: sum(c.ins[o][0] for o in b) for e, b in c.body.items()}
        print(c.side.ver, 'routines', len(sz), 'bytes', sum(sz.values()), 'instructions', len(c.ins))
        print('  by bank', {'%02X' % (0xC0 + b): (sum(1 for e in sz if e >> 16 == b), sum(v for e, v in sz.items() if e >> 16 == b)) for b in sorted({e >> 16 for e in sz})})
        print('  pull the caller\'s frame:', len(c.pulls), 'several DB at an absolute operand:', sum(
            1 for o in c.ins if len(c.db.get(o, ())) > 1 and OPS[c.rom[o]][1] in ('abs', 'absx', 'absy') and c.side.operand(o)[1] >= 0x2000 and OPS[c.rom[o]][0] not in ('jsr', 'jmp')))
        ins = collections.Counter(len(shape(v)) for v in c.input.values())
        outs = collections.Counter(len(shape(v)) for v in c.liveout.values())
        print('  inputs', sorted(ins.items()), 'outputs', sorted(outs.items()))


if __name__ == '__main__':
    import analysis     # so that the pickle names this module, not __main__
    analysis.main()
