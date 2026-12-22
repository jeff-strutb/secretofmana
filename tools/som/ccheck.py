#!/usr/bin/env python3
"""ccheck.py: what can be seen of a lot's C without running it.

    ccheck.py NN [NN ...]     the lots; `all` for every one

Every routine filed once with a full header; both versions compile without a
warning; and each routine names the same calls and the same places as its
listing. A place the C reaches another way (a neighbour plus an offset) is
reported too: look, and leave it if it is right.
"""
import json, os, re, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import final, names, rom as R  # noqa: E402
import gen  # noqa: E402

SYM = re.compile(r'\b(?:j?(?:ram_7F|ram|sram|rom|mem)_[0-9A-F]+|f[nj]_[0-9A-F]{6}(?:_[ax]\d+(?:x\d+)?)?|tbl_[0-9A-F]{6}|jmp_[0-9A-F]{6})\b')
HWN = set(names.HW.values())
PLACES = {r[1] for k in ('ram', 'rom') for t in names.read(k).values() for r in t.at.values()}
FIELDS = ('WHAT IT DOES:', 'HOW:', 'WAITS:', 'Entry:', 'Exit:')


def strip(t):
    return re.sub(r'/\*.*?\*/|//[^\n]*', lambda m: '\n' * m.group(0).count('\n'), t, flags=re.S)


def functions(path):
    """name -> body text of each function defined in a file."""
    t = final.back(strip(open(path).read()))
    out = {}
    for m in re.finditer(r'^[A-Za-z_][^;{}()#]*?\b(\w+)\s*\([^;{}]*\)\s*\{', t, re.M):
        i, d = m.end(), 1
        while i < len(t) and d:
            d += {'{': 1, '}': -1}.get(t[i], 0)
            i += 1
        out[m.group(1)] = t[m.end():i]
    return out


def syms(t):
    s = set(SYM.findall(t))
    s |= {w for w in re.findall(r'\b[A-Z][A-Z0-9]+\b', t) if w in HWN}
    s |= {w for w in re.findall(r'\b[a-z_]\w+\b', t) if w in PLACES}
    return s


def listing(n):
    """routine -> the names its listing uses."""
    out, k = {}, None
    for l in open(os.path.join(gen.LOTS, '%02d.txt' % n)):
        m = re.match(r'(?:struct )?\w+ (f[nj]_\w{6})\(.*\);   US', l)
        if m:
            k = m.group(1); out[k] = set()
        elif k and l.startswith('  runs on into '):
            out[k] |= syms(l)
        elif k and l.startswith('  ALSO ENTERED'):
            out[k] |= {'+' + re.search(r'\b(f[nj]_\w+)\(', l).group(1)}
        elif k and re.match(r'(us |jp |   )(L\d+:|J\d+:)?\s', l) and not re.match(r'  \w', l):
            out[k] |= syms(l)
            if l.strip().startswith(('jmp (', 'jsr (', 'us      jmp (', 'us      jsr (')):
                out[k] |= syms(l)
    return out


def main():
    idx = json.load(open(os.path.join(gen.LOTS, 'index.json')))
    want = [i['lot'] for i in idx] if sys.argv[1:] == ['all'] else [int(a) for a in sys.argv[1:]]
    tags = names.tags()
    where = {}
    for (jp, o), (name, f, text) in tags.items():
        where[('fj_%06X' if jp else 'fn_%06X') % R.addr(o)] = (name, f, text)
    bad = 0

    def say(*a):
        nonlocal bad
        bad += 1
        print(*a)
    byname = {}
    for k, (name, f, _) in where.items():
        byname.setdefault(name, []).append(k)
    cache = {}
    for n in want:
        ids = idx[n]['routines']
        files = sorted({where[k][1] for k in ids if k in where})
        pieces = {'fn_' + l[:6] for l in open(os.path.join(names.CFG, 'parts.csv')) if re.match(r'[0-9A-F]{6},', l)}
        ids = [k for k in ids if k not in pieces]
        miss = [k for k in ids if k not in where]
        if miss:
            say('lot %02d: %d routines not filed: %s' % (n, len(miss), ' '.join(miss[:20])))
        for f in files:
            cache.setdefault(f, functions(os.path.join(gen.SRC, f)))
        lst = listing(n)
        for k in ids:
            if k not in where:
                continue
            name, f, text = where[k]
            for x in FIELDS:
                if x not in text:
                    say('%s %s: header has no "%s"' % (f, k, x))
            if len(byname[name]) > 1:
                say('%s %s: the name %s is also %s' % (f, k, name, [j for j in byname[name] if j != k][0]))
            if k not in cache[f]:
                say('%s %s: tagged but not defined there' % (f, k))
                continue
            # names used, through the file's own static helpers
            more = {w[1:] for w in lst.get(k, ()) if w[0] == '+'}
            for w in more - set(cache[f]):
                say('%s %s: its other width is not defined: %s' % (f, k, w))
            used, todo, seen = set(), [cache[f][w] for w in {k} | more if w in cache[f]], set()
            while todo:
                b = todo.pop()
                used |= syms(b)
                for w in set(re.findall(r'\b\w+(?=\s*\()', b)) & set(cache[f]):
                    if w not in seen and not w.startswith(('fn_', 'fj_')):
                        seen.add(w); todo.append(cache[f][w])
            a, b = lst.get(k, set()), used
            a, b = {w for w in a if w[0] != '+'} - {k} - more, b - {k} - more
            calls = lambda s: {w for w in s if w[:3] in ('fn_', 'fj_', 'tbl', 'jmp')}
            if calls(a) - calls(b):
                say('%s %s: not called: %s' % (f, k, ' '.join(sorted(calls(a) - calls(b)))))
            if calls(b) - calls(a):
                say('%s %s: called, not in the listing: %s' % (f, k, ' '.join(sorted(calls(b) - calls(a)))))
            pa, pb = a - calls(a), b - calls(b)
            glob = syms(strip(open(os.path.join(gen.SRC, f)).read()))
            if pa - pb - glob:
                say('%s %s: places not used: %s' % (f, k, ' '.join(sorted(pa - pb - glob))))
        # compile, with any placeholder the headers do not have yet
        have = open(os.path.join(gen.INC, 'ram.h')).read() + open(os.path.join(gen.INC, 'rom.h')).read()
        have = set(re.findall(r'#define (\w+)', have))
        with tempfile.TemporaryDirectory() as d:
            extra = ''
            for f in files:
                for s in set(re.findall(r'\bj?(?:ram_7F|ram|sram|rom|mem)_[0-9A-F]+\b', open(os.path.join(gen.SRC, f)).read())) - have:
                    extra += '#ifndef %s\n#define %s 0x%06Xu\n#endif\n' % (s, s, gen.off_of(s)[1])
            open(os.path.join(d, 'extra.h'), 'w').write(extra)
            jobs = [(f, v, subprocess.Popen(['clang', '-std=c11', '-fsyntax-only', '-Wall', '-Wextra', '-Wmissing-braces', '-ferror-limit=30', '-DJP=%d' % v,
                                             '-I', gen.INC, '-include', os.path.join(d, 'extra.h'), os.path.join(gen.SRC, f)], stderr=subprocess.PIPE, text=True))
                    for f in files for v in (0, 1)]
            for f, v, p in jobs:
                e = p.communicate()[1]
                if e:
                    say('%s, %s version:\n%s' % (f, 'JP' if v else 'US', e.strip().replace(gen.SRC + '/', '')))
        print('lot %02d: %d of %d routines filed in %d files' % (n, len(ids) - len(miss), len(ids), len(files)))
    print('nothing found' if not bad else '%d findings' % bad)
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main())
