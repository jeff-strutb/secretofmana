"""emit.py: writes the symbolic assembly (called by gen.py).

Each routine goes to the file its C is in, under asm/som, with the C's
header above it. A routine whose C is not filed yet goes to
build/som/asm/unfiled/, so that the images can be built at any time.
"""
import collections, json, os, re, shutil, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import final, names, rom as R  # noqa: E402
from codemap import rows  # noqa: E402

ASM = os.path.join(R.ROOT, 'asm', 'som')
UNFILED = os.path.join(R.BUILD, 'asm', 'unfiled')


def hexa(o):
    return '$%06X' % R.addr(o)


class Emit:
    def __init__(self, P, syms):
        self.P, self.syms, self.raw = P, syms, collections.Counter()

    def ins(self, c, o, t):
        """One instruction in asar's words."""
        mn, size, opd = t
        mode, v = c.text(o)[1:3]
        if mode in ('sr', 'sriy'):
            opd = opd.replace('$%02X' % v, str(v))
        elif mode in ('long', 'longx') and mn not in ('jsl', 'jml'):
            m = re.match(r'(\w+)(?:\+(\d+))?(.*)', opd)
            a = self.value(m.group(1), c)
            if a is not None and a + int(m.group(2) or 0) != v:
                if (a + int(m.group(2) or 0)) & 0xFFFF == v:
                    opd = 'bank0(%s)%s%s' % (m.group(1), '+' + m.group(2) if m.group(2) else '', m.group(3))
                elif (v >> 16) < 0x40 and v & 0xFFFF == (a + int(m.group(2) or 0)) & 0xFFFF:
                    opd = 'mirror(%s,%d)%s' % (m.group(1) + ('+' + m.group(2) if m.group(2) else ''), v >> 16, m.group(3))
                else:
                    self.raw['long %s for %06X' % (opd, v)] += 1
        elif opd.startswith('#at_'):
            opd = '#lo16(%s)' % opd[4:]
        if mn in ('jsl', 'jml') and mode == 'long' and v >> 16 < 0x40 and re.match(r'f[nj]_', opd):
            opd = 'low(%s)' % opd
        opd = re.sub(r'\b([LJ]\d+)\b', r'.\1', opd) if mode in ('rel', 'rell', 'abs', 'long') and mn[0] in 'bj' else opd
        if mode == 'rell' and mn != 'per':      # a long branch that goes round the end of its bank
            def far(cc, oo):
                d = cc.side.operand(oo)[1] - (oo + 3)
                return -65536 if d > 32767 else 65536 if d < -32768 else 0
            a = far(c, o)
            b = far(self.P.jp, self.P.pair[o]) if c is self.P.us and o in self.P.pair else a
            if a or b:
                opd += '+ver(%d,%d)' % (a, b)
        if mode == 'rel' and opd.startswith('$'):   # dead code that aims inside an instruction
            t, z = v, 0
            while t not in c.input:
                t -= 1
                z += 1
            opd = '%s+%d' % (self.P.code_name(c, t), z)
        if '$' in opd and mode not in ('imm', 'immm', 'immx', 'blk') and mn != 'pea':
            self.raw['%s %s' % (mn, opd)] += 1
        s = {'b': '.b', 'w': '.w', 'l': '.l', '': ''}[size]
        if mode in ('rel', 'rell', 'blk', 'imp', 'acc') or mn in ('jsl', 'jml', 'rep', 'sep') or mode in ('absi', 'absxi', 'absil'):
            s = ''
        if mode in ('absi', 'absxi', 'absil'):
            s = '.w'
        return ('%s%s %s' % (mn, s, opd)).rstrip()

    def value(self, sym, c):
        if sym in self.syms:
            return self.syms[sym][0 if c is self.P.us else 1]
        for a, n in names.HW.items():
            if n == sym:
                return a
        return None

    def routine(self, e, q, head):
        P, out = self.P, []
        k = P.rid(e, q)
        title = (e if e is not None else q) >> 16 == 0x20
        at = '%title_at' if title else '%at'
        one = None if e is not None and q is not None else 'us' if q is None else 'jp'
        if one:
            out.append('if %s' % ('!JP' if one == 'jp' else '!JP == 0'))
        out += ['; ' + l if l else ';' for l in head]
        pos = {'us': e, 'jp': q}
        state = ''      # which version's block is open
        out.append('    %s(%s, %s)' % (at, hexa(e if e is not None else q), hexa(q if q is not None else e)))
        out.append('%s:' % k)
        L = P.lines(e, q)

        both = []

        def enter(w):
            nonlocal state
            if w == state:
                return
            if state and w and not both:
                out.append('else')
                both.append(1)
                state = w
                return
            if state:
                out.append('endif')
            both.clear()
            if w:
                out.append('if %s' % ('!JP' if w == 'jp' else '!JP == 0'))
            state = w
        i = 0
        while i < len(L):
            which, lab, o, t = L[i]
            pair = None
            if which == 'us' and i + 1 < len(L) and L[i + 1][0] == 'jp' and P.pair.get(o) == L[i + 1][2] and state == '':
                t2 = L[i + 1][3]
                if t[:2] == t2[:2] and t[2][:2] == t2[2][:2] == '#$' and lab == L[i + 1][1]:
                    pair = L[i + 1][2]
                    t = t[:2] + ('#ver(%s,%s)' % (t[2][1:], t2[2][1:]),)
                    which = ''
            c = P.jp if which == 'jp' or one == 'jp' else P.us
            if one:
                where = {one: o}
                w = ''
            else:
                w = which
                where = {'': {'us': o, 'jp': pair if pair is not None else P.pair.get(o)}, 'us': {'us': o}, 'jp': {'jp': o}}[which]
            enter(w)
            if any(pos[v] != a for v, a in where.items()):
                a, b = where.get('us', where.get('jp')), where.get('jp', where.get('us'))
                out.append('    %s(%s, %s)' % (at, hexa(a), hexa(b)))
            if lab:
                out.append('.%s:' % lab)
            out.append('    ' + self.ins(c, o, t))
            for v, a in where.items():
                cc = P.us if v == 'us' else P.jp
                pos[v] = a + cc.ins[a][0]
            i += 2 if pair is not None else 1
        enter('')
        if one:
            out.append('endif')
        return out

    def tables(self):
        """name -> (US offset, Japanese offset, US members, Japanese members)"""
        P = self.P
        back = dict(P.table_back())
        for r in rows('tables.csv'):
            if r['us'] and r['jp']:
                back.setdefault(int(r['jp'], 16) - 0xC00000, int(r['us'], 16) - 0xC00000)
        out = {}

        def mem(c, t, ident):
            un = c.map.unused.get(t, ())
            return [ident(q) if i not in un and q in c.input else None for i, q in enumerate(c.map.tables[t])]
        for t in P.us.map.tables:
            out[t] = [t, None, mem(P.us, t, P.ident), None]
        for t in P.jp.map.tables:
            u = back.get(t)
            if u in out:
                out[u][1], out[u][3] = t, mem(P.jp, t, P.ident_jp)
            else:
                out[-t] = [None, t, None, mem(P.jp, t, P.ident_jp)]
        return out

    def table(self, u, j, mu, mj):
        name = 'tbl_%06X' % R.addr(u if u is not None else j)
        title = (u if u is not None else j) >> 16 == 0x20
        at = '%title_at' if title else '%at'
        out = []

        def dw(ms):
            for m in ms:
                out.append('    dw lo16(%s)' % m if m else '    skip 2')
        if u is None or j is None:
            out.append('if %s' % ('!JP' if u is None else '!JP == 0'))
            a = u if j is None else j
            out.append('    %s(%s, %s)' % (at, hexa(a), hexa(a)))
            out.append(name + ':')
            dw(mu or mj)
            out.append('endif')
            return out
        out.append('    %s(%s, %s)' % (at, hexa(u), hexa(j)))
        out.append(name + ':')
        if mu == mj:
            dw(mu)
        else:
            out.append('if !JP'); dw(mj); out.append('else'); dw(mu); out.append('endif')
        return out


HEAD = '; %s\n'
# What still stands for an address instead of naming it.
BARE = re.compile(r'\b(?:at_)?(?:fn|fj|tbl|jmp)_[0-9A-F]{6}\w*|\bj?(?:ram_7F|ram|sram|rom|mem|hw)_[0-9A-F]+\b|(?<!#)(?<!# )\$[0-9A-F]{2,6}\b')


def bare(lines):
    """The addresses a routine's assembly does not name yet."""
    out = set()
    for l in lines:
        l = final.out(l)
        if not l.startswith('    %') and not l.startswith(';') and not l.startswith('if '):
            t = l.strip()
            if not t.startswith(('mvn', 'mvp', 'pea', 'per')):
                out |= set(BARE.findall(re.sub(r'#(?:ver\([^)]*\)|\$[0-9A-F]+)', '#', t)))
    return sorted(out)


def write(P, syms):
    E = Emit(P, syms)
    files = collections.OrderedDict()
    owner, unnamed = {}, {}
    unfiled = 0
    for e, q in P.order:
        t = P.tags.get((False, e)) if e is not None else P.tags.get((True, q))
        if t:
            f = os.path.join(ASM, t[1][:-2] + '.asm')
            head = [re.sub(r'^\s*\* ?', '', l).rstrip() for l in t[2].strip('\n').split('\n')]
            head = [l for i, l in enumerate(head) if l or 0 < i < len(head) - 1]
        else:
            f = os.path.join(UNFILED, names.module(e if e is not None else q) + '.asm')
            head = ['@routine not filed yet: ' + P.rid(e, q)]
            unfiled += 1
        text = E.routine(e, q, head)
        files.setdefault(f, []).append('\n'.join(text))
        owner[P.rid(e, q)] = f
        left = bare(text) if t else ['not filed']
        if left:
            unnamed[P.rid(e, q)] = left
    # tables go with the first routine that uses them
    use = {}
    for ver, c in (('us', P.us), ('jp', P.jp)):
        for o in c.side.list:
            mn, mode, v, *_ = c.text(o)
            t = o & ~0xFFFF | v if mode == 'absxi' else None
            if o in c.indirect:
                r = next((r for r in rows('indirect.csv') if r[ver] and int(r[ver], 16) - 0xC00000 == o), None)
                if r['targets'] != 'pointers' and not r['targets'].startswith(('handlers', 'at ')):
                    t = int(next(z for z in rows('tables.csv') if z['us'] == r['targets'])[ver], 16) - 0xC00000
            if t is not None:
                use.setdefault((ver, t), P.code_name(c, c.own[o]))
    for k, (u, j, mu, mj) in sorted(E.tables().items()):
        own = use.get(('us', u)) or use.get(('jp', j))
        f = owner.get(own) or os.path.join(UNFILED, 'tables.asm')
        files.setdefault(f, []).append('; The jump table of %s.\n' % (own or 'nothing found') + '\n'.join(E.table(u, j, mu, mj)))
    # what an earlier run wrote and nothing fills now
    keep = set(files)
    for top in (ASM, UNFILED):
        for d, _, fs in os.walk(top):
            for f in fs:
                p = os.path.join(d, f)
                if f.endswith('.asm') and p not in keep and os.path.basename(p) != 'main.asm' and '/sound/driver/' not in p:
                    os.remove(p)
    import gen
    for f, parts in files.items():
        c = os.path.join(R.ROOT, 'src', 'som', os.path.relpath(f, ASM)[:-4] + '.c')
        top = '; Not filed yet.'
        if os.path.exists(c):
            m = re.match(r'\s*/\*(.*?)\*/', open(c).read(), re.S)
            top = '\n'.join('; ' + re.sub(r'^\s*\*? ?', '', l).strip() for l in m.group(1).strip().split('\n')) if m and '@routine' not in m.group(1) else '; ' + os.path.basename(c)[:-2].replace('_', ' ') + '.'
        gen.put(f, final.out(top + '\n\n' + '\n\n'.join(parts) + '\n'))
    n = '; names.inc: every place the assembly names. Written by tools/som/gen.py.\n\nincludeonce\n\n'
    for a, h in sorted(names.HW.items()):
        n += '%s = $%04X\n' % (h, a)
    same = [(s, v) for s, v in syms.items() if v[0] == v[1]]
    diff = [(s, v) for s, v in syms.items() if v[0] != v[1]]
    n += '\n' + ''.join('%s = $%06X\n' % (s, v[0]) for s, v in sorted(same, key=lambda z: (z[1][0], z[0])))
    diff.sort(key=lambda z: (z[1][0], z[0]))
    n += '\nif !JP\n' + ''.join('%s = $%06X\n' % (s, v[1]) for s, v in diff) + 'else\n' + ''.join('%s = $%06X\n' % (s, v[0]) for s, v in diff) + 'endif\n'
    gen.put(os.path.join(ASM, 'include', 'names.inc'), n)
    m = '; main.asm: both versions of the game, routine by routine, over the intake image\n; tools/som/build.py lays down (the ROM with every code byte inverted).\n; Written by tools/som/gen.py.\n\nhirom\ncheck bankcross off\n\nincsrc "include/macros.inc"\nincsrc "include/names.inc"\n\n'
    fl = sorted(os.path.relpath(f, ASM) for f in files if f.startswith(ASM + os.sep))
    m += ''.join('incsrc "%s"\n' % f for f in fl)
    gen.put(os.path.join(ASM, 'main.asm'), m)
    ul = sorted(f for f in files if f.startswith(UNFILED))
    gen.put(os.path.join(R.BUILD, 'asm', 'all.asm'), 'incsrc "%s"\n' % os.path.join(ASM, 'main.asm') + ''.join('incsrc "%s"\n' % f for f in ul))
    json.dump(unnamed, open(os.path.join(R.BUILD, 'unnamed.json'), 'w'))
    print('asm: %d routines still have an address without a name (%d such addresses)' % (len(unnamed), len({a for l in unnamed.values() for a in l})))
    print('asm: %d files, %d routines not filed yet, %d operands left as numbers' % (len(fl), unfiled, sum(E.raw.values())))
    for k, v in E.raw.most_common(15):
        print('   ', v, k)
