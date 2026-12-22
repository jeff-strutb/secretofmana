#!/usr/bin/env python3
"""progress.py: the README's progress blocks and pictures, from what the build measured.

    progress.py             rewrite the two blocks between README.md's markers, and
                            docs/som/progress.svg and docs/som/progress-map.svg
    progress.py --check     change nothing; exit 1 if any of them is stale
    progress.py --print     print the blocks only

Progress is code bytes over all the code bytes of the game, code nothing
reaches included. A routine's bytes count

  written  when its C is there but not certified;
  M1       when its C is there and the equivalence check certified it;
  M2       when it is M1 and its assembly is byte exact and symbolic too.

What is written counts in neither M1 nor M2. The inputs are under build/som:

  routines.json     every routine of each version: part, bytes, C file
  equiv.json        what equiv.py certified of each version
  image.json        what build.py found byte exact
  unnamed.json      routines whose assembly has an address without a name yet
  spc/equiv.json    the sound driver, which both versions share

An input that is not there counts as 0 and is shown as not measured. The
sound driver's bytes are one lump: its M2 waits until its assembly has no
differing byte. --build DIR and --readme FILE read and write elsewhere.
"""
import argparse, json, os, sys

import pictures

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PICTURES = 'docs/som/progress.svg', 'docs/som/progress-map.svg'
VERSIONS = (('us', 'Secret of Mana (US)'), ('jp', 'Seiken Densetsu 2 (Japan)'))
PARTS = (('engine', 'Engine: maps, events, screen'), ('actor', 'Actors and enemies'), ('menu', 'Menus, windows, text'),
         ('sprite', 'Sprites and effects'), ('mode7', 'Mode 7 flight'), ('title', 'Title program'),
         ('sound', 'Sound, S-CPU side'))
DRIVER = 'Sound driver (SPC700)'
NONE = 'not measured yet'
BAR_W, CELL_W = 40, 12


class Count:
    """Code bytes: all, written but not certified, M1, M2. None: not measured."""

    def __init__(self, code=None, written=None, m1=None, m2=None):
        self.code, self.written, self.m1, self.m2 = code, written, m1, m2

    def __add__(self, other):
        def add(a, b):
            return b if a is None else a if b is None else a + b
        return Count(*(add(getattr(self, k), getattr(other, k)) for k in ('code', 'written', 'm1', 'm2')))


def load(build, name):
    p = os.path.join(build, name)
    if not os.path.exists(p):
        return {}
    with open(p, encoding='utf-8') as f:
        return json.load(f)


def count_version(ver, routines, equiv, image, unnamed):
    """part -> Count, of one version's S-CPU code."""
    rows = routines.get(ver)
    if rows is None:
        return {}
    ids = [r['id'] for r in rows]
    if len(ids) != len(set(ids)):
        raise SystemExit('progress: routines.json lists a %s routine twice' % ver)
    eq, im = equiv.get(ver), image.get(ver)
    certified = set(eq.get('ok', ())) - set(eq.get('failed', ())) if eq is not None else set()
    exact = set(im.get('routines_ok', ())) - set(unnamed) if im is not None else set()
    out = {}
    for r in rows:
        c = out.setdefault(r['module'], Count(0, 0, None if eq is None else 0, None if eq is None or im is None else 0))
        n = r['bytes']
        c.code += n
        if not r.get('written'):
            continue
        if (r.get('of') or r['id']) not in certified:       # a piece of another routine runs, and stands, with it
            c.written += n
            continue
        c.m1 += n
        if r['id'] in exact:
            c.m2 += n
    if im is not None and im.get('code_bytes') not in (None, sum(c.code for c in out.values())):
        print('progress: %s: image.json has %d code bytes, routines.json %d' % (
            ver, im['code_bytes'], sum(c.code for c in out.values())), file=sys.stderr)
    return out


def count_driver(spc):
    if spc.get('code_bytes') is None:
        return Count()
    m1 = spc.get('code_bytes_ok')
    diff = spc.get('asm_diff')
    m2 = None if m1 is None or diff is None else m1 if diff == 0 and spc.get('asm_bytes') else 0
    return Count(spc['code_bytes'], None if m1 is None else spc['code_bytes'] - m1, m1, m2)


def pct(a, b):
    """One decimal, rounded down: 100.0% is said of nothing unfinished."""
    return '%.1f%%' % (1000 * a // b / 10) if b else '0.0%'


def bar(a, b, width):
    n = width * a // b if b else 0
    return '█' * n + '░' * (width - n)


def cell(a, c, bars=True):
    if c.code is None or a is None:
        return NONE
    return '%s%s: %s B' % ('`%s` ' % bar(a, c.code, CELL_W) if bars else '', pct(a, c.code), format(a, ','))


def table_row(name, c):
    return '| %s | %s | %s | %s | %s |' % (
        name, NONE if c.code is None else format(c.code, ',') + ' B', cell(c.written, c, False), cell(c.m1, c), cell(c.m2, c))


def total(counts):
    t = Count()
    for c in counts:
        t = t + c
    return t


def differing(image, ver):
    d = image.get(ver, {}).get('diff')
    return NONE if d is None else '%s differing byte%s' % (format(d, ','), '' if d == 1 else 's')


def ran(equiv, ver):
    e = equiv.get(ver, {})
    if 'instructions' not in e:
        return NONE
    return '%s of %s; %d routines have some that never ran' % (
        format(e['instructions_run'], ','), format(e['instructions'], ','), len(e.get('partly', ())))


class Measured:
    def __init__(self, build):
        self.routines, self.equiv, self.image = (load(build, n + '.json') for n in ('routines', 'equiv', 'image'))
        self.unnamed = load(build, 'unnamed.json')
        self.spc = load(build, os.path.join('spc', 'equiv.json'))
        self.driver = count_driver(self.spc)
        self.by = {v: count_version(v, self.routines, self.equiv, self.image, self.unnamed) for v, _ in VERSIONS}
        self.whole = {v: total(list(self.by[v].values()) + [self.driver]) for v, _ in VERSIONS}
        self.both = total([c for v, _ in VERSIONS for c in self.by[v].values()] + [self.driver])

    def headline(self):
        return 'M1 %s, M2 %s' % tuple(NONE if a is None else pct(a, self.both.code) for a in (self.both.m1, self.both.m2))

    def rows(self, v):
        by, known = self.by[v], [k for k, _ in PARTS]
        rows = [(name, by.get(k, Count(0, 0, 0, 0) if by else Count())) for k, name in PARTS]
        rows += [('Other (%s)' % k, by[k]) for k in sorted(by) if k not in known]
        return rows + [(DRIVER, self.driver)]


def status_block(m):
    out = []
    if m.both.code:
        out += ['**%s** of %s B of code: both versions, the sound driver they share counted once, and code '
                'nothing reaches included.' % (m.headline(), format(m.both.code, ','))]
    else:
        out += ['**M1 and M2: %s.**' % NONE]
    out += ['', '```']
    for key, what in (('m1', 'M1  C written and certified by the equivalence check'),
                      ('m2', 'M2  assembly byte exact and symbolic as well')):
        out.append(what)
        for v, _ in VERSIONS:
            c, a = m.whole[v], getattr(m.whole[v], key)
            known = c.code is not None and a is not None
            out.append('    %s  %s  %s' % (v.upper(), bar(a if known else 0, c.code or 0, BAR_W),
                                           '%6s   %s / %s B' % (pct(a, c.code), format(a, ','), format(c.code, ',')) if known else NONE))
    out += ['```']

    missing, zero = [], []
    for v, _ in VERSIONS:
        if v not in m.routines:
            missing.append('the code of the %s version' % v.upper())
        elif v not in m.equiv:
            zero.append('the C of the %s version against its assembly' % v.upper())
        elif v not in m.image:
            zero.append('the assembly of the %s version' % v.upper())
    if m.driver.code is None:
        missing.append('the sound driver')
    if missing and m.both.code:
        out += ['', 'Not measured yet, so not in the totals above: %s.' % ', '.join(missing)]
    if zero:
        out += ['', 'Not measured yet, so counted as 0 above: %s.' % ', '.join(zero)]

    out += ['', '![Progress of each version by part of the game](%s)' % PICTURES[0], '',
            '![Every routine by part of the game, coloured by status](%s)' % PICTURES[1], '',
            'Every box is one routine, sized by its code bytes (the US version\'s where it has the routine) and '
            'grouped by part of the game: blue M2, light blue M1 only, amber C written but not certified, grey to '
            'do. A routine both versions have is drawn once, with the lower status of the two. Hover a box for its '
            'name and place.', '',
            '| | US | Japan |', '|---|---|---|',
            '| ROM image rebuilt from source | %s | %s |' % tuple(differing(m.image, v) for v, _ in VERSIONS),
            '| Routines certified | %s | %s |' % tuple(certified(m, v) for v, _ in VERSIONS),
            '| Instructions the check ran, sound driver aside | %s | %s |' % tuple(ran(m.equiv, v) for v, _ in VERSIONS), '',
            'A routine counts in M1 with all its bytes once every state tried agrees, those of instructions '
            'no state reached included. Four pieces of the unpacker that only run as copies in its stack frame count '
            'with it. Percentages are rounded down. Written C counts in neither M1 nor M2 until it '
            'is certified. Generated by `tools/som/progress.py`.']
    return '\n'.join(out)


def certified(m, v):
    if v not in m.routines or v not in m.equiv or 'routines' not in m.spc:
        return NONE
    return '%s of %s, and %d of %d in the sound driver' % (
        format(len(m.equiv[v]['ok']), ','), format(sum(not r.get('of') for r in m.routines[v]), ','), m.spc['routines_ok'], m.spc['routines'])


def detail_block(m):
    out = []
    for v, title in VERSIONS:
        if m.whole[v].code is None:
            out += ['**%s**: %s.' % (title, NONE), '']
            continue
        out += ['**%s**' % title, '',
                '| Part | Code | Written, not certified | M1 | M2 |', '|---|--:|--:|---|---|']
        out += [table_row(n, c) for n, c in m.rows(v)]
        out += [table_row('**All**', m.whole[v]), '']
    return '\n'.join(out[:-1])


def place(ident):
    """fn_C0730E, or fj_C3032C of the Japanese version alone -> C0:730E."""
    a = ident.split('_')[1]
    return ('JP ' if ident.startswith('fj') else '') + a[:2] + ':' + a[2:]


def boxes(m):
    """Every routine once, for the map: (part, name, place, bytes, status)."""
    names, found = dict(PARTS), {}
    for v, _ in VERSIONS:
        ok = set(m.equiv.get(v, {}).get('ok', ()))
        exact = set(m.image.get(v, {}).get('routines_ok', ())) - set(m.unnamed)
        for r in m.routines.get(v, ()):
            st = (pictures.TODO if not r.get('written') else pictures.WRITTEN if (r.get('of') or r['id']) not in ok
                  else pictures.M2 if r['id'] in exact else pictures.M1)
            if r['id'] in found:
                old = found[r['id']]
                found[r['id']] = old[:4] + (max(old[4], st, key=pictures.ORDER.index),)
            else:
                found[r['id']] = (names.get(r['module'], r['module']), r['name'], place(r['id']), r['bytes'], st)
    out = list(found.values())
    if m.spc:
        import spcequiv, spcmap
        d = spcmap.Map()
        never = {}
        for a, (n, _) in spcequiv.DEAD.items():
            k = d.owner(a)['name']
            never[k] = never.get(k, 0) + n
        best = pictures.M2 if m.spc['asm_diff'] == 0 else pictures.M1
        for r in d.routines:
            dead, at = never.get(r['name'], 0), 'SPC700 $%04X' % r['address']
            done = r['name'] not in m.spc['failed']
            out.append((DRIVER, r['name'], at, r['size'] - dead, best if done else pictures.WRITTEN))
            if dead:
                out.append((DRIVER, r['name'] + ', which no state can run', at, dead, pictures.WRITTEN))
    return out


def drawn(m):
    """The two pictures, or nothing while something is not measured."""
    if any(c.code is None or c.m1 is None or c.m2 is None for c in list(m.whole.values()) + [m.driver]):
        return {}
    title = 'Secret of Mana: ' + m.headline()
    groups = [(name, [('Whole game', m.whole[v].code, m.whole[v].m1, m.whole[v].m2)] +
               [(n, c.code, c.m1, c.m2) for n, c in m.rows(v)]) for v, name in VERSIONS]
    note = '%s B of code in both versions, the shared sound driver counted once. Blue: M2. Light blue: M1 only. Grey: to do.'
    return {PICTURES[0]: pictures.bars(title, note % format(m.both.code, ','), groups, pct),
            PICTURES[1]: pictures.treemap(title + '. Every routine, sized by its code bytes', boxes(m))}


def put_block(text, name, body, readme):
    start, end = '<!-- %s:start -->' % name, '<!-- %s:end -->' % name
    i, j = text.find(start), text.find(end)
    if i < 0 or j < i:
        raise SystemExit('progress: %s has no %s markers' % (readme, name))
    return text[:i] + start + '\n' + body + '\n' + text[j:]


def main(argv):
    ap = argparse.ArgumentParser(description='the README\'s progress blocks and pictures')
    ap.add_argument('--check', action='store_true', help='exit 1 if anything is stale')
    ap.add_argument('--print', action='store_true', help='print the blocks only')
    ap.add_argument('--build', default=os.path.join(ROOT, 'build', 'som'))
    ap.add_argument('--readme', default=os.path.join(ROOT, 'README.md'))
    a = ap.parse_args(argv)
    m = Measured(a.build)
    status, detail = status_block(m), detail_block(m)
    if a.print:
        print(status + '\n\n' + detail)
        return 0
    with open(a.readme, encoding='utf-8') as f:
        text = f.read()
    want = {a.readme: put_block(put_block(text, 'progress', status, a.readme), 'progress-detail', detail, a.readme)}
    for name, svg in drawn(m).items():
        want[os.path.join(os.path.dirname(os.path.abspath(a.readme)), name)] = svg
    stale = []
    for path, new in want.items():
        old = open(path, encoding='utf-8').read() if os.path.exists(path) else None
        if new == old:
            continue
        stale.append(os.path.relpath(path, ROOT))
        if not a.check:
            os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
            with open(path, 'w', encoding='utf-8', newline='\n') as f:
                f.write(new)
    if a.check:
        if stale:
            print('progress: stale: %s; run tools/som/progress.py' % ', '.join(stale), file=sys.stderr)
        return int(bool(stale))
    print(status.split('\n')[0])
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
