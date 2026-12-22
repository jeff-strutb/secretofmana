"""forms.py: routines entered with registers of another width.

Some callers reach a routine with a 16-bit accumulator or index registers
where the others have 8 bits. The bytes are the same, what they do is not, so
the C has a second form of such a routine, named for the width: _a16, _x8.
Only a routine that does something with the register before it sets the width
itself has forms.
"""
import collections
from isa65816 import OPS

XS = {'ldx', 'ldy', 'stx', 'sty', 'tax', 'tay', 'txa', 'tya', 'inx', 'iny', 'dex', 'dey', 'cpx', 'cpy', 'phx', 'phy', 'plx', 'ply', 'txy', 'tyx', 'mvn', 'mvp'}
MS = {'lda', 'sta', 'stz', 'adc', 'sbc', 'cmp', 'and', 'ora', 'eor', 'bit', 'pha', 'pla', 'txa', 'tya', 'trb', 'tsb'}
RMW = {'asl', 'lsr', 'rol', 'ror', 'inc', 'dec'}


def suffix(c, e, mode):
    _, m, x = c.ins[e]
    return '_' + ('a%d' % (16 - 8 * mode[0]) if mode[0] != m else '') + ('x%d' % (16 - 8 * mode[1]) if mode[1] != x else '')


def feels(mn, mode, dm, dx):
    return dm and (mn in MS or mn in RMW) or dx and (mn in XS or mode in ('dpx', 'dpy', 'absx', 'absy', 'longx', 'dpxi', 'absxi', 'dpiy', 'dpily', 'sriy'))


def region(c, e, dm, dx):
    """The instructions of e run with the other widths: instruction ->
    (m, x) there, whether any of them minds, the calls and jumps out of the
    routine made meanwhile, and whether the bytes stop making sense."""
    code, minds, out, bad = {}, set(), {}, set()
    seen, work = set(), [(e, dm, dx, ())]
    while work:
        st = work.pop()
        if st in seen:
            continue
        seen.add(st)
        o, dm, dx, ps = st
        mn, mode, v, n, m, x = c.text(o)
        if dm or dx:
            code[o] = (m ^ dm, x ^ dx)
            if mode == 'immm' and dm or mode == 'immx' and dx:
                bad.add(o)
                continue
            if feels(mn, mode, dm, dx):
                minds.add(o)
        if mn in ('sep', 'rep'):
            dm, dx = dm and not v & 0x20, dx and not v & 0x10
        elif mn == 'php':
            ps += ((dm, dx),)
        elif mn == 'plp':
            (dm, dx), ps = (ps[-1], ps[:-1]) if ps else ((False, False), ps)
        if (dm or dx) and o in c.call:
            for t in c.call[o]:
                out[o, t] = (dm, dx)
        for t in c.succ[o]:
            if c.own[t] != c.own[e]:
                if dm or dx:
                    out[o, t] = (dm, dx)
            elif dm or dx or ps:
                work.append((t, dm, dx, ps))
    return code, minds, out, bad


def find(c):
    """c.form: (call or jump, target) -> widths it arrives with, for the
    targets that have a form; c.forms: (routine, widths) -> its region, the
    arrivals, and those made inside other forms; c.bent: joins inside a
    routine reached with other widths."""
    ent = set(c.entry)
    todo, reg, came = [], {}, collections.defaultdict(set)
    c.bent = {}
    for o in c.ins:
        mn, mode, v, n, m, x = c.text(o)
        if mn in ('sep', 'rep', 'plp'):
            continue
        for t in list(c.call.get(o, ())) + list(c.succ[o] if o not in c.call else ()):
            _, m2, x2 = c.ins[t]
            if (m, x) == (m2, x2):
                continue
            if t in ent:
                came[t, bool(m != m2), bool(x != x2)].add((o, None))
            else:
                c.bent[o, t] = (m, x)
    todo = list(came)
    while todo:
        k = todo.pop()
        if k in reg:
            continue
        reg[k] = region(c, *k)
        for (o, t), (dm, dx) in reg[k][2].items():
            if t in ent:
                came[t, dm, dx].add((o, k))
                todo.append((t, dm, dx))
    real = {k for k, r in reg.items() if r[1]}
    while True:     # one that hands the widths on to one that minds
        more = {k for k, r in reg.items() if k not in real and any((t, dm, dx) in real for (o, t), (dm, dx) in r[2].items())}
        if not more:
            break
        real |= more
    c.form, c.forms = {}, {}
    for k in real:
        e, dm, dx = k
        _, m, x = c.ins[e]
        w = (m ^ dm, x ^ dx)
        sites = {o for o, p in came[k] if p is None}
        inner = {(o, (p[0], (c.ins[p[0]][1] ^ p[1], c.ins[p[0]][2] ^ p[2]))) for o, p in came[k] if p is not None and p in real}
        if not sites and not inner:
            continue
        code, _, out, bad = reg[k]
        c.forms[e, w] = {'code': code, 'sites': sites, 'inner': inner, 'bad': bad,
                         'out': {(o, t): (c.ins[t][1] ^ a, c.ins[t][2] ^ b) for (o, t), (a, b) in out.items() if (t, a, b) in real}}
        for o in sites:
            c.form[o, e] = w


def kept(k, w):
    """The registers a routine keeps when entered with the widths w."""
    if not w:
        return k
    return k | (2 if k & 1 and not w[0] else 0) | (0 if w[1] else (8 if k & 4 else 0) | (32 if k & 16 else 0))


def masks(c, usedef, ALL, NZ, analysis_moved):
    """What each form reads and must hand back."""
    F = c.forms
    for f in F.values():
        f['in'] = f['live'] = f['may'] = 0
        f['must'] = ALL
    ch = True
    while ch:
        ch = False
        for (e, w), f in F.items():
            body, code = c.body[e], f['code']
            need = 0
            for o in f['sites']:
                need |= c.after[o] if o in c.call else c.liveout[c.own[o]]
            for o, k in f['inner']:
                need |= c.after[o] if o in c.call else F[k]['live'] if k in F else c.liveout[k[0]]
            keep = kept(c.keeps[e], w)
            use, must, may = dict.fromkeys(body, 0), dict.fromkeys(body, ALL), 0
            go = True
            while go:
                go = False
                for o in reversed(body):
                    mn, mode, v, n, m, x = c.text(o)
                    m, x = code.get(o, (m, x))
                    u, d = usedef(mn, mode, m, x, v)
                    if o in c.match:
                        # kept over the routine: read only if its pull is wanted; close enough here
                        u = 0 if u & ~keep == 0 or all(c.after[p] & usedef(*(lambda t, w: (t[0], t[1], *w, t[2]))(c.text(p), code.get(p, c.text(p)[4:6])))[1] & ~NZ == 0 for p in c.match[o]) else u
                    af, mu = (0, ALL) if c.succ[o] else (need & ~keep, 0)
                    for t in c.succ[o]:
                        if c.own[t] == e and t in use:
                            af |= use[t]; mu &= must[t]
                        else:
                            g = F.get((t, f['out'].get((o, t))))
                            af |= g['in'] if g else c.goes(t, need & ~keep)
                            mu &= g['must'] if g else c.must[t]
                            may |= g['may'] if g else c.may[t]
                    bf, km = af, 0
                    ts = c.call.get(o)
                    if ts:
                        km = ALL; cu = 0
                        for t in ts:
                            g = F.get((t, f['out'].get((o, t)))) or F.get((t, c.form.get((o, t))))
                            km &= g['must'] if g else c.must[t] & ~kept(c.keeps[t], c.form.get((o, t)))
                            cu |= g['in'] if g else c.goes(t, af)
                            may |= g['may'] if g else c.may[t] & ~c.keeps[t]
                        bf = af & ~km | cu
                    k = analysis_moved(mn, m, x, af, mode, v)
                    bf = bf & ~d | (u if k is None else k)
                    may |= d
                    mu |= d | km
                    if bf != use[o] or mu != must[o]:
                        use[o], must[o] = bf, mu
                        go = True
            new = {'may': may & ~keep, 'must': must[e] & ~keep, 'live': need & may & ~keep}
            new['in'] = use[e] | new['live'] & ~must[e]
            for a, b in new.items():
                if f[a] != b:
                    f[a] = b; ch = True
