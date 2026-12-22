#!/usr/bin/env python3
"""versions.py: the two versions' code set side by side.

Instructions of the US and Japanese ROMs are matched in address order: runs
of instructions unique in both anchor the match, and what lies between is
compared directly. Matched instructions give, by their operands, where each
table, routine and work RAM field of one version lies in the other.

    versions.py        writes build/som/versions.pkl and prints the match
"""
import bisect, collections, concurrent.futures, difflib, os, pickle, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import codemap, rom as R  # noqa: E402
from isa65816 import OPS, length  # noqa: E402

PKL = os.path.join(R.BUILD, 'versions.pkl')


class Side:
    """One version's instructions, each at one width, owned bytes disjoint."""

    def __init__(self, ver):
        self.ver, self.map = ver, codemap.settled(ver)
        self.rom, self.list, self.ins = self.map.rom, [], {}
        last = -1
        for o in sorted(self.map.ins):
            fs = self.map.ins[o]
            m, x = max(fs) if len({length(self.rom[o], a, b) for a, b in fs}) == 1 else self.pick(o, fs)
            n = length(self.rom[o], m, x)
            if o < last:
                continue
            self.ins[o] = (n, m, x)
            self.list.append(o)
            last = o + n

    def pick(self, o, fs):
        """The width whose next instruction is one the map knows."""
        best = sorted(fs, key=lambda f: (o + length(self.rom[o], *f) in self.map.ins, f))
        return best[-1]

    def operand(self, o):
        n, m, x = self.ins[o]
        op = self.rom[o]
        mode = OPS[op][1]
        v = int.from_bytes(self.rom[o + 1:o + n], 'little')
        if mode in ('rel', 'rell') and op != 0x62:
            w = 8 * (n - 1)
            d = v - (1 << w) if v >> (w - 1) else v
            return mode, (o & ~0xFFFF) | ((o + n + d) & 0xFFFF)
        return mode, v

    def key(self, o, strict):
        """What is the same in both versions whatever moved."""
        op = self.rom[o]
        mode, v = self.operand(o)
        if mode in ('imm', 'dp', 'dpx', 'dpy', 'dpi', 'dpxi', 'dpiy', 'dpil', 'dpily', 'sr', 'sriy') or \
                mode in ('immm', 'immx') and self.ins[o][0] == 2:
            return (op, v) if strict else (op,)
        if mode in ('abs', 'absx', 'absy') and v < 0x2000 | (v >= 0x2100 and v < 0x4400) and op not in (0x20, 0x4C):
            return (op, v) if strict else (op,)
        return (op,)


# Banks whose code lies in another bank in the Japanese version.
MOVED = {0x08: 0x0A, 0x0C: 0x09}


def match(u, j, bank):
    a = [o for o in u.list if o >> 16 == bank]
    b = [o for o in j.list if o >> 16 == MOVED.get(bank, bank)]
    ka, kb = [u.key(o, True) for o in a], [j.key(o, True) for o in b]
    out = {}
    N = 10

    def grams(k):
        c = collections.defaultdict(list)
        for i in range(len(k) - N + 1):
            c[tuple(k[i:i + N])].append(i)
        return c
    ga, gb = grams(ka), grams(kb)
    pairs = sorted((v[0], gb[g][0]) for g, v in ga.items() if len(v) == 1 and len(gb.get(g, ())) == 1)
    # longest increasing chain
    tails, idx, prev = [], [], [-1] * len(pairs)
    for i, (_, y) in enumerate(pairs):
        p = bisect.bisect_left(tails, y)
        if p == len(tails):
            tails.append(y); idx.append(i)
        else:
            tails[p] = y; idx[p] = i
        prev[i] = idx[p - 1] if p else -1
    chain, i = [], idx[-1] if idx else -1
    while i >= 0:
        chain.append(pairs[i]); i = prev[i]
    chain.reverse()
    for x, y in chain:
        for k in range(N):
            out.setdefault(x + k, y + k)
    # between anchors
    px, py = 0, 0
    done = sorted(out.items()) + [(len(a), len(b))]
    for x, y in done:
        if x > px and y > py and (x - px) * (y - py) < 40_000_000:
            for tag in (True, False):
                sa = [u.key(o, tag) for o in a[px:x]]
                sb = [j.key(o, tag) for o in b[py:y]]
                for m in difflib.SequenceMatcher(None, sa, sb, False).get_matching_blocks():
                    if m.size >= (1 if x - px < 60 else 4):
                        for k in range(m.size):
                            if px + m.a + k not in out and (not tag or True):
                                out[px + m.a + k] = py + m.b + k
                if tag and any(px + i not in out for i in range(x - px)):
                    break
        px, py = x + 1, y + 1
    # keep it one to one and in order
    res, last = {}, -1
    for x in sorted(out):
        if out[x] > last:
            res[a[x]] = b[out[x]]
            last = out[x]
    return a, b, res


def build():
    with concurrent.futures.ProcessPoolExecutor(2) as ex:
        u, j = ex.map(Side, ('us', 'jp'))
    pair = {}
    for bank in sorted({o >> 16 for o in u.list}):
        a, b, m = match(u, j, bank)
        pair.update(m)
        print('%02X us %6d jp %6d matched %6d' % (0xC0 + bank, len(a), len(b), len(m)))
    for r in codemap.rows('unpaired.csv'):
        o = int(r['us'], 16) - 0xC00000
        assert pair.pop(o) == int(r['jp'], 16) - 0xC00000, r
    # Operands: where each address of one lies in the other.
    votes = collections.defaultdict(collections.Counter)
    for o, q in pair.items():
        (mode, v), (_, w) = u.operand(o), j.operand(q)
        if mode in ('abs', 'absx', 'absy', 'absxi', 'absi'):
            code = u.rom[o] in (0x20, 0x4C, 0x7C, 0xFC)
            votes[('code' if code else 'abs', o >> 16, v)][w] += 1
        elif mode in ('long', 'longx'):
            votes[('long', 0, v)][w] += 1
    return {'us': u, 'jp': j, 'pair': pair, 'votes': votes}


def load():
    return pickle.load(open(PKL, 'rb'))


def main():
    os.makedirs(R.BUILD, exist_ok=True)
    d = build()
    pickle.dump(d, open(PKL, 'wb'))
    split = {k: c for k, c in d['votes'].items() if len(c) > 1}
    print('operands %d, moved %d, with two places %d' % (
        len(d['votes']), sum(k[2] != c.most_common(1)[0][0] for k, c in d['votes'].items()), len(split)))
    for k, c in list(split.items())[:40]:
        print(k[0], hex(k[1]), hex(k[2]), [(hex(a), n) for a, n in c.most_common(4)])


if __name__ == '__main__':
    import versions     # so that the pickle names this module, not __main__
    versions.main()
