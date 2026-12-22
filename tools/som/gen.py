#!/usr/bin/env python3
"""gen.py: writes what follows from the code map and the names.

  src/som/include/hw.h, ram.h, rom.h, routines.h   names and prototypes for the C
  asm/som/**/*.asm, asm/som/include/names.inc       the symbolic assembly, each
                                                    routine filed where its C is
  build/som/lots/NN.txt                             the listing a routine's C is
                                                    written from
  build/som/routines.json                           the routine list with sizes

    gen.py [headers] [asm] [lots] [list]     nothing named: headers, asm, list
"""
import collections, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import final, names, program, rom as R  # noqa: E402
from isa65816 import OPS  # noqa: E402

INC = os.path.join(R.ROOT, 'src', 'som', 'include')
ASM = os.path.join(R.ROOT, 'asm', 'som')
SRC = os.path.join(R.ROOT, 'src', 'som')
LOTS = os.path.join(R.BUILD, 'lots')
BANNER = '/* %s: %s\n   Written by tools/som/gen.py; do not edit. */\n'
A8 = 'lda sta adc sbc and ora eor cmp bit tsb trb stz asl lsr rol ror inc dec pha pla txa tya'.split()
X8 = 'ldx ldy stx sty cpx cpy inx dex iny dey phx phy plx ply tax tay txy tyx tsx'.split()


def put(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if not os.path.exists(path) or open(path).read() != text:
        open(path + '.new', 'w').write(text)
        os.replace(path + '.new', path)


def off_of(sym):
    m = re.fullmatch(r'(j?)(ram_7F|ram|sram|rom|mem|hw)_([0-9A-F]+)', sym)
    if not m:
        return None
    j, k, h = m.groups()
    a = int(h, 16)
    return bool(j), a | {'ram_7F': 0x7F0000, 'ram': 0x7E0000, 'sram': 0x300000}.get(k, 0)


def used_in_c():
    """Placeholder names the C uses."""
    out = set()
    for d, _, fs in os.walk(SRC):
        for f in fs:
            if f.endswith('.c'):
                out |= set(re.findall(r'\bj?(?:ram_7F|ram|sram|rom|mem|hw)_[0-9A-F]+\b', open(os.path.join(d, f)).read()))
    return out


def symbols(P):
    """Every address name in use: name -> (US address, Japanese address)."""
    out = {}
    for t in (P.ram, P.romn):
        for m in names.MODULES:
            for a, (size, name, row) in t[m].at.items():
                out[name] = (a, P.jp_addr(a), row)
        for a, (size, name, row) in t['jp'].at.items():
            out[name] = (a, a, row)
    for s in set(P.unnamed) | used_in_c():
        j, a = off_of(s)
        out.setdefault(s, (a, a if j else P.jp_addr(a), None))
    return out


def headers(P):
    hw = BANNER % ('hw.h', 'the hardware registers by their standard names.') + '#ifndef SOM_HW_H\n#define SOM_HW_H\n'
    hw += ''.join('#define %-9s 0x%04Xu\n' % (n, a) for a, n in sorted(names.HW.items())) + '#endif\n'
    put(os.path.join(INC, 'hw.h'), hw)
    syms = symbols(P)
    for f, what, lo, hi in (('ram.h', 'work RAM and cartridge RAM.', 0, 0xC00000), ('rom.h', "the ROM's tables and data.", 0xC00000, 1 << 24)):
        g = 'SOM_' + f.replace('.', '_').upper()
        t = BANNER % (f, what) + '#ifndef %s\n#define %s\n' % (g, g)
        for n, (a, b, row) in sorted(syms.items(), key=lambda s: (s[1][0], s[0])):
            if lo <= a < hi:
                v = '0x%06Xu' % a if a == b else 'VER(0x%06Xu, 0x%06Xu)' % (a, b)
                t += '#define %-32s %s%s\n' % (n, v, '  /* %s%s: %s */' % (row['type'], '[%s]' % row['count'] if int(row['count'] or 1) > 1 else '', row['meaning']) if row else '')
        put(os.path.join(INC, f), t + '#endif\n')
    t = BANNER % ('routines.h', "every routine's prototype.") + '#ifndef SOM_ROUTINES_H\n#define SOM_ROUTINES_H\n#include "machine.h"\n\n'
    rets = {}
    for k, (i, o) in P.sig.items():
        if len(o) > 1:
            rets[P.ret_type(o)] = o
    t += '/* What a routine hands back when it is more than one thing. */\n'
    for r, o in sorted(rets.items()):
        t += '%s { %s };\n' % (r, ' '.join('%s %s;' % (ty, n) for n, ty in o))
    ptrs = '\n/* Where a routine lies in its bank, for the pointers the game keeps. */\n'
    pro = ''
    for e, q in P.order:
        k = P.rid(e, q)
        if k in P.parts:
            continue
        cond = None if e is not None and q is not None else 'JP' if e is None else '!JP'
        w = lambda s: s if not cond else '#if %s\n%s#endif\n' % (cond, s)
        pro += w(P.proto(k) + ';\n')
        for z, (b, _, fe, fq) in P.forms.items():
            if b == k:
                g = None if fe is not None and fq is not None else 'JP' if fe is None else '!JP'
                pro += P.proto(z) + ';\n' if not g else '#if %s\n%s;\n#endif\n' % (g, P.proto(z))
        if P.pointed(e, q):
            a, b = (R.addr(z) & 0xFFFF if z is not None else 0 for z in (e, q))
            ptrs += w('#define at_%s %s\n' % (k, '0x%04Xu' % (a or b) if a == b or not a or not b else 'VER(0x%04Xu, 0x%04Xu)' % (a, b)))
    t += ptrs + '\n/* Jump tables and jumps through a pointer: the index (or pointer) picks the routine. */\n'
    for k, d in sorted(P.disp.items()):
        c = None if d['us'] and d['jp'] else 'JP' if d['jp'] else '!JP'
        s = P.proto(k) + ';\n'
        t += s if not c else '#if %s\n%s#endif\n' % (c, s)
    put(os.path.join(INC, 'routines.h'), final.out(t + '\n/* Routines. */\n' + pro + '#endif\n'))


# ---- the writing lots ----

def short(P, k):
    if k not in P.sig:
        return ''
    i, o = P.sig[k]
    f = lambda l: ','.join(n + ('.' if n[-1].isdigit() else '') + {'u16': '16', 'u8': '8', 'bool': ''}[t] for n, t in l)
    return '(%s)%s' % (f(i), ' -> ' + f(o) if o else '')


def listing(P, e, q, inside=(None, None)):
    out, L, i = [], P.lines(e, q), 0
    if P.rid(e, q) in P.parts:
        out.append('      A PIECE OF %s: it only runs as the copy that routine makes; write no C for it' % P.parts[P.rid(e, q)])
    while i < len(L):
        which, lab, o, (mn, size, opd) = L[i]
        if which == 'us' and i + 1 < len(L) and L[i + 1][0] == 'jp':
            w2, l2, o2, (m2, s2, op2) = L[i + 1]
            if P.pair.get(o) == o2 and (mn, size) == (m2, s2) and opd[:1] == op2[:1] == '#' and opd[1:2] == '$' == op2[1:2]:
                which, opd = '', '#VER(%s,%s)' % (opd[1:], op2[1:])
                i += 1
        c = P.jp if which == 'jp' else P.us if e is not None else P.jp
        if e is None:
            c = P.jp
        mn_, mode, v, n, m, x = c.text(o)
        ins = inside[c is P.jp]
        if ins and o in c.forms[ins]['code']:
            m, x = c.forms[ins]['code'][o]
        w = '.8' if mn in A8 and m or mn in X8 and x else '.16' if mn in A8 or mn in X8 else ''
        note = ''
        if mode in ('dpi', 'dpxi', 'dpiy', 'sriy'):
            db = sorted(b for b in c.db.get(o, ()) if b is not None)
            note = 'bank %02X' % (0x7E if 0x7E in db else max(db)) if db else 'bank ?'
        elif mode in ('dpx', 'dpy'):
            note = 'dp'
        elif mode == 'blk':
            note = 'to bank, from bank'
        if (mode.startswith('dp') or mode in ('sr', 'sriy')) and c.frame(o):
            k = sorted(c.frame(o))
            far = P.frame[c.side.ver, c.own[o]]['inner']
            if len(k) == 1 and k[0] > far:
                note += (', ' if note else '') + 'stack%d' % k[0]
            elif mode in ('sr', 'sriy') and len(k) == 1:
                note += (', ' if note else '') + ('the return address' if k[0] > 0 else 'what was pushed %d bytes in' % -k[0])
        if mn in ('jsr', 'jsl', 'jmp', 'jml'):
            k = opd.strip('()[]').replace(',x', '')
            if mode in ('absi', 'absil') and o in c.indirect:
                k = 'jmp_%06X' % R.addr(o if c is P.us else P.back[o])
                note = k + short(P, k)
            else:
                for t in list(c.call.get(o, ())) or c.succ[o]:
                    if P.code_name(c, t) == k:
                        opd += P.form(c, o, t, ins)
                if o in c.map.moved:        # a copy in work RAM
                    k = P.code_name(c, c.map.moved[o])
                    note = 'the copy of ' + k + short(P, k)
                else:
                    note = short(P, opd if opd in P.sig else k)
        elif mn == 'rts' and o in c.indirect:
            note = short(P, 'jmp_%06X' % R.addr(o if c is P.us else P.back[o]))
        elif opd.startswith('fn_') or opd.startswith('fj_'):
            for t in c.succ[o]:
                if P.code_name(c, t) == opd:
                    opd += P.form(c, o, t, ins)
                    break
            note = 'leaves the routine: ' + short(P, opd)
        out.append('%-3s%-4s %s%s %s%s' % (which, (lab + ':') if lab else '', mn, w, opd, '    ; ' + note if note else ''))
        i += 1
    return out


def ends(P, e, q, inside=(None, None)):
    """What follows a routine that runs off its end."""
    c, a = (P.us, e) if e is not None else (P.jp, q)
    o = c.body[a][-1]
    nxt = o + c.ins[o][0]
    if nxt in c.succ[o] and c.own.get(nxt) != a and c.text(o)[0] not in ('jmp', 'jml', 'bra', 'brl'):
        return P.code_name(c, nxt) + P.form(c, o, nxt, inside[c is P.jp])
    return None


def packet(P, group):
    out = []
    for e, q in group:
        k = P.rid(e, q)
        c, a = (P.us, e) if e is not None else (P.jp, q)
        size = sum(c.ins[o][0] for o in c.body[a])
        where = 'C US %s JP %s' % ('%02X:%04X' % (R.addr(e) >> 16, e & 0xFFFF) if e is not None else 'none',
                                   '%02X:%04X' % (R.addr(q) >> 16, q & 0xFFFF) if q is not None else 'none')
        out.append('=' * 72)
        out.append('%s;   %s   %d bytes' % (P.proto(k), where[2:], size))
        n, m, x = c.ins[a]
        fr = P.frame[c.side.ver, a]
        out.append('  entry A%d X%d D=%s DB=%s, ends %s' % (16 - 8 * m, 16 - 8 * x, '/'.join('%04X' % d for d in sorted(c.pages(a)) if d != program.analysis.FREE) or ('given' if a in c.heir else 'any'),
                                                          '/'.join('%02X' % d for d in sorted(d for d in c.db.get(a, ()) if d is not None)), fr['end']))
        for way, regs in zip(('comes in with', 'goes out with'), P.halves(k)):
            for r in regs:
                out.append('  %s %s: only its high byte means anything, the low byte may be anything' % (way, r))
        cs = sorted({P.code_name(c, c.own[o]) for o in c.callers.get(a, ())})
        js = sorted({P.code_name(c, c.own[o]) for o in c.jumps.get(a, ()) if c.own[o] != a})
        ts = [t + ' index ' + ' '.join('%d' % i for i, z in d[c.side.ver] if z == a)[:60] for t, d in P.disp.items() if d[c.side.ver] and any(z == a for _, z in d[c.side.ver])]
        if cs:
            out.append('  called by ' + ' '.join(cs[:10]) + (' and %d more' % (len(cs) - 10) if len(cs) > 10 else ''))
        if js:
            out.append('  jumped to by ' + ' '.join(js[:10]) + (' and %d more' % (len(js) - 10) if len(js) > 10 else ''))
        if ts:
            out.append('  in ' + '; '.join(ts[:4]))
        if not cs and not js and not ts and not P.pointed(e, q):
            out.append('  nothing found calls it (dead code, or reached from outside the code)')
        if fr['pulls'] and not fr['drop']:
            out.append('  pulls what its jumpers pushed: ' + ', '.join('%s%s' % (p['op'], ' = parameter ' + p['param'] if p['param'] else '') for p in fr['pulls']))
        if fr['drop']:
            out.append('  can drop its caller\'s return address (drop = true)')
        out += listing(P, e, q)
        f = ends(P, e, q)
        if f:
            out.append('  runs on into %s%s' % (f, short(P, f)))
        for z, (b, w, fe, fq) in P.forms.items():
            if b == k:
                ins = ((fe, w) if fe is not None else None, (fq, w) if fq is not None else None)
                out.append('  ALSO ENTERED WITH A%d X%d, as %s;' % (16 - 8 * w[0], 16 - 8 * w[1], P.proto(z)))
                out += listing(P, e if fe is not None else None, q if fq is not None else None, ins)
                f = ends(P, e, q, ins)
                if f:
                    out.append('  runs on into %s%s' % (f, short(P, f)))
        out.append('')
    return '\n'.join(out)


def split(P, per=2100):
    """Lots of about `per` instructions: whole routines, in order, one bank
    each, cut where no routine runs on into the next if it can be helped."""
    lots, cur, n = [], [], 0
    old = os.path.join(LOTS, 'index.json')
    if os.path.exists(old):     # lots once cut stay as they are
        at = {}
        for l in json.load(open(old)):
            for k in l['routines']:
                at[k] = l['lot']
        here, out = 0, [[] for _ in range(max(at.values()) + 1)]
        for e, q in P.order:
            here = at.get(P.rid(e, q), here)
            out[here].append((e, q, names.module(e if e is not None else q)))
        return out
    for i, (e, q) in enumerate(P.order):
        c, a = (P.us, e) if e is not None else (P.jp, q)
        k = len(c.body[a])
        bank = names.module(a)
        if cur and (bank != cur[0][2] or a >> 16 != cur[0][3] or n >= per * 1.15 or n >= per * 0.9 and not ends(P, cur[-1][0], cur[-1][1])):
            lots.append(cur)
            cur, n = [], 0
        cur.append((e, q, bank, a >> 16))
        n += k
    lots.append(cur)
    out = []
    for l in lots:      # small banks go with the lot before them in the same part
        n = sum(len(P.us.body[e]) if e is not None else len(P.jp.body[q]) for e, q, *_ in l)
        if out and n < 500 and out[-1][0][2] == l[0][2]:
            out[-1] += l
        else:
            out.append(l)
    return out


def lots(P):
    ls = split(P)
    os.makedirs(LOTS, exist_ok=True)
    idx = []
    for i, l in enumerate(ls):
        g = [(e, q) for e, q, *_ in l]
        t = packet(P, g)
        put(os.path.join(LOTS, '%02d.txt' % i), t)
        ids = [P.rid(e, q) for e, q in g]
        idx.append({'lot': i, 'module': l[0][2], 'first': ids[0], 'last': ids[-1], 'routines': ids, 'chars': len(t), 'lines': t.count('\n')})
    json.dump(idx, open(os.path.join(LOTS, 'index.json'), 'w'))
    print('%d lots, %d routines, %.1f M characters, lines %d to %d' % (
        len(idx), sum(len(i['routines']) for i in idx), sum(i['chars'] for i in idx) / 1e6, min(i['lines'] for i in idx), max(i['lines'] for i in idx)))


# ---- the routine list ----

def filed(P, e, q):
    """(final name, file, header) of a routine whose C is written."""
    return P.tags.get((False, e)) if e is not None else P.tags.get((True, q))


def rlist(P):
    out = {'us': [], 'jp': []}
    for e, q in P.order:
        t = filed(P, e, q)
        for ver, c, a in (('us', P.us, e), ('jp', P.jp, q)):
            if a is not None:
                k = P.rid(e, q)
                t = filed(P, e, q)
                out[ver].append({'id': k, 'of': P.parts.get(k), 'name': t[0] if t else None, 'module': names.module(a), 'bytes': sum(c.ins[o][0] for o in c.body[a]),
                                 'file': t[1] if t else None, 'written': bool(t)})
    json.dump(out, open(os.path.join(R.BUILD, 'routines.json'), 'w'))
    for v, l in out.items():
        print('%s: %d routines, %d bytes, written %d' % (v, len(l), sum(r['bytes'] for r in l), sum(r['bytes'] for r in l if r['written'])))


def main():
    what = sys.argv[1:] or ['headers', 'asm', 'list']
    P = program.Program()
    # Walking every line first finds every name in use.
    if 'headers' in what or 'asm' in what:
        for e, q in P.order:
            P.lines(e, q)
        headers(P)
    if 'lots' in what:
        lots(P)
    if 'asm' in what:
        import emit
        emit.write(P, symbols(P))
    if 'list' in what:
        rlist(P)


if __name__ == '__main__':
    main()
