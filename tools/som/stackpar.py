"""What a routine reads or writes in the stack bytes its caller left there.

LDA $05,S right after a JSR reads past the return address: the byte the calling
routine pushed before the call. In the C such a byte is a parameter called
stack5 (the distance the routine sees at its entry), and one the routine
writes is part of its result under the same name. A routine reached by a jump
sees the bytes of the one that jumped, so the jumper takes and hands back the
same ones, at its own distance.
"""
import os
import csv
import rom as R

PUSH = {'pha': 'm', 'phx': 'x', 'phy': 'x', 'php': 1, 'phb': 1, 'phk': 1, 'phd': 2, 'pea': 2, 'pei': 2, 'per': 2}
PULL = {'pla': 'm', 'plx': 'x', 'ply': 'x', 'plp': 1, 'plb': 1, 'pld': 2}


def arguments():
    """config/som/stack_args.csv: {version: {entry: bytes}}."""
    out = {'us': {}, 'jp': {}}
    with open(os.path.join(R.ROOT, 'config', 'som', 'stack_args.csv')) as f:
        for r in csv.DictReader(f):
            for v in out:
                out[v][int(r[v], 16) - 0xC00000] = int(r['bytes'])
    return out


def bugs(c):
    """config/som/stack_bugs.csv: reads of the stack that belong to nobody."""
    with open(os.path.join(R.ROOT, 'config', 'som', 'stack_bugs.csv')) as f:
        us = [int(r['us'], 16) - 0xC00000 for r in csv.DictReader(f)]
    return set(us) if c.side.ver == 'us' else {c.side.pair[o] for o in us if o in c.side.pair}


def walk(c, e, args):
    """(reads, writes, exits, calls): reads and writes as {(distance, size)},
    exits as [(the distances written by then, the routine jumped to or None,
    depth)], calls as [(distances written by then, the routine, depth with its
    return address)]."""
    reads, writes, exits, calls = set(), set(), set(), set()
    seen, work = set(), [(e, 0, frozenset())]
    while work:
        st = work.pop()
        if st in seen or len(seen) > 20000:
            continue
        seen.add(st)
        o, d, wr = st
        mn, mode, v, n, m, x = c.text(o)
        w = {'m': 2 - m, 'x': 2 - x}
        ks = c.frame(o) if o not in c.stray else ()
        for k in ks:
            if k <= 0:
                continue
            z = 2 if mode in ('sriy', 'dpi', 'dpiy', 'dpxi') else 3 if mode in ('dpil', 'dpily') else 2 - (x if mn in ('ldx', 'ldy', 'stx', 'sty', 'cpx', 'cpy') else m)
            ps = [(k, z)] if z < 3 else [(k, 2), (k + 2, 1)]
            if mn in ('sta', 'stx', 'sty', 'stz') and mode in ('sr', 'dp'):
                writes.add((k, z))
                wr |= {k}
            else:
                for q, z in ps:
                    if q not in wr:
                        reads.add((q, z))
                    if mn in ('inc', 'dec', 'asl', 'lsr', 'rol', 'ror', 'tsb', 'trb'):
                        writes.add((q, z))
                        wr |= {q}
        if mn in PUSH:
            d += w.get(PUSH[mn], PUSH[mn])
        elif mn in PULL:
            d = max(0, d - w.get(PULL[mn], PULL[mn]))
        elif mn in ('rts', 'rtl') and c.succ[o]:
            calls |= {(wr, t, d - 2) for t in c.call.get(o, ())}
            for t in c.succ[o]:
                work.append((t, d - c.map.pops[o, t], wr))
            continue
        elif mn in ('tcs', 'txs') and c.succ[o]:
            d = max(0, c.depth(c.succ[o][0]) or 0)
        elif mn == 'jsr' and mode == 'abs':
            d -= args.get(o & ~0xFFFF | v, 0)
        for t in c.call.get(o, ()):
            calls.add((wr, t, d + (3 if mn == 'jsl' else 2)))
        if mn in ('rts', 'rtl', 'rti'):
            exits.add((wr, None, 0))
        for t in () if o in c.wide else c.succ[o]:
            if t in c.input and c.own[t] == t and c.own[t] != c.own[o]:
                exits.add((wr, t, d))
            elif c.own[t] == c.own[o]:
                work.append((t, d, wr))
    return reads, writes, exits, calls


def cells(s):
    """{distance: size} without bytes named twice: words where some
    instruction takes the word, bytes elsewhere."""
    out, had = {}, set()
    for k, z in sorted(s, key=lambda t: (-t[1], t[0])):
        for i in range(k, k + z):
            if i in had:
                continue
            if i == k and z == 2 and k + 1 not in had:
                out[k] = 2
                had |= {k, k + 1}
            else:
                out[i] = 1
                had.add(i)
    return out


def find(c, args):
    """{entry: (in {distance: size}, out {distance: size})} of one version."""
    ret = lambda e: 3 if c.callers.get(e) and all(c.text(o)[0] == 'jsl' for o in c.callers[e]) or not c.callers.get(e) and any(
        c.text(o)[0] == 'rtl' for o in c.body[e]) else 2
    c.stray = bugs(c)
    want = {c.own[o] for o in c.ins if any(k > 0 for k in c.frame(o))}
    ways = {e: walk(c, e, args) for e in want}
    for e in args:
        ways[e] = ({k for k in ways[e][0] if k[0] > 2}, set(), set(), set())
    I = {e: cells({k for k in w[0] if k[0] > ret(e)}) for e, w in ways.items()}
    O = {e: cells({k for k in w[1] if k[0] > ret(e)}) for e, w in ways.items()}

    def add(T, j, k, s):
        """A place of j's caller's, unless it is known already."""
        if s == 2 and (k in T[j] and T[j][k] == 2):
            return False
        have = {i for q, z in T[j].items() for i in range(q, q + z)}
        miss = [i for i in range(k, k + s) if i not in have]
        if not miss:
            return False
        if s == 2 and len(miss) == 2:
            T[j][k] = 2
        else:
            for i in miss:
                T[j][i] = 1
        return True
    # Those that jump to one of these see the same bytes; those that call one
    # hand on what lies in their own caller's stack.
    new = {e for e in ways if I[e] or O[e]}
    while new:
        more = set()
        for t in new:
            for o in list(c.jumps.get(t, ())) + list(c.callers.get(t, ())):
                j = c.own[o]
                if j not in ways:
                    ways[j] = walk(c, j, args)
                    I[j], O[j] = {}, {}
                r = ret(j)
                for wr, q, d in list(ways[j][2]) + list(ways[j][3]):
                    if q == t:
                        for k, s in I[t].items():
                            if k > d + r and k - d not in wr and add(I, j, k - d, s):
                                more.add(j)
                        for k, s in O[t].items():
                            if k > d + r and add(O, j, k - d, s):
                                more.add(j)
        new = more
    # A byte written on some ways only must come in as well.
    change = True
    while change:
        change = False
        for e, (_, _, exits, _) in ways.items():
            for k, s in O.get(e, {}).items():
                if k in I[e]:
                    continue
                for wr, q, d in exits:
                    if k not in wr and (q is None or k + d not in O.get(q, {}) or k + d in I.get(q, {})):
                        I[e][k] = s
                        change = True
                        break
    return {e: (I[e], O[e]) for e in ways if I[e] or O[e]}
