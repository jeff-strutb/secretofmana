#!/usr/bin/env python3
"""spcemit.py: writes the sound driver's assembly from its map, names and headers.

    spcemit.py           asm/som/sound/driver/*.asm and *.inc
    spcemit.py --check   exit 1 if a file there differs from what would be written

The instructions come from the driver's bytes (spcmap.py), the names and the
comments at branch targets from config/som/spc, and each routine's header
from the block above its C. Tables of addresses are dw lists and tables of
registers db lists of names; all other tables are incbin, cut from the
user's own image by spcbuild.py.
"""
import glob, os, re, sys, textwrap

import rom, spc700, spcmap

ASM = os.path.join(rom.ROOT, 'asm', 'som', 'sound', 'driver')
SRC = os.path.join(rom.ROOT, 'src', 'som', 'sound', 'driver')


def comment(text, width=88):
    return textwrap.wrap(text, width, initial_indent='; ', subsequent_indent='; ', break_on_hyphens=False)


def headers():
    """Routine address -> its header's lines; file -> its opening comment."""
    out, tops = {}, {}
    for path in glob.glob(os.path.join(SRC, '*.c')):
        s = open(path).read()
        for block in re.findall(r'/\*\n( \* @routine SPC:.*?)\n \*/', s, re.S):
            lines = [l[3:] for l in block.split('\n')]
            out[int(lines[0].split()[1][4:], 16)] = lines
        top = re.match(r'/\*\n(.*?)\n \*/', s, re.S).group(1)
        tops[os.path.basename(path)[:-2]] = [l[3:] for l in top.split('\n')]
    return out, tops


class Emitter:
    def __init__(self):
        self.m = m = spcmap.Map()
        self.headers, self.tops = headers()
        self.labels = {r['address']: r for r in m.labels}
        self.names = {}
        self.spans = [(r['address'], r['address'] + r.get('size', 1), r['name']) for r in m.io + m.ram]
        self.tables = [(t['address'], t['address'] + t['size'], t['name']) for t in m.tables]
        self.over = {r['address']: r['operand'] for r in spcmap.rows('operands.csv')}
        self.values = {r['address']: r['value'] for r in spcmap.rows('immediates.csv')}
        self.dsp = {r['address']: r['name'] for r in spcmap.rows('dsp.csv')}
        self.known = {n for _, _, n in self.spans} | set(self.dsp.values())
        for a in m.branch_targets:
            if a not in m.entry and a not in self.labels and spcmap.IMAGE <= a < spcmap.IMAGE_END:
                raise SystemExit('spcemit.py: $%04X has no name in labels.csv' % a)

    def expression(self, text):
        """A name from the csv files as asar takes it: ! before a define."""
        return re.sub(r'[A-Za-z_]\w*', lambda w: ('!' if w.group(0) in self.known else '') + w.group(0), text)

    def data(self, a):
        """Name plus offset of a data address."""
        inside = [s for s in self.spans + self.tables if s[0] <= a < s[1]]
        if not inside:
            raise SystemExit('spcemit.py: no name for $%04X' % a)
        start, _, name = max(inside, key=lambda s: s[0])
        return self.expression(name) + ('+%d' % (a - start) if a > start else '')

    def code(self, a, here):
        if a in self.m.entry:
            return self.m.entry[a]['name']
        o = self.m.owner(a)
        return ('.' if o is here else o['name'] + '_') + self.labels[a]['name']

    def instruction(self, a, here):
        op = self.m.mem[a]
        t = spc700.OPS[op][0]
        jump = op in (0x3F, 0x5F)

        def name(field, v):
            if field == 'r' or jump:
                return self.code(v, here)
            if field == 'i':
                if a in self.values:
                    return self.expression(self.values[a])
                if self.is_dsp(a, op):
                    n = v if v in self.dsp else v & 0x0F
                    return '!' + self.dsp[n] + ('+%d' % (v - n) if v != n else '')
                return '$%02X' % v
            if field == 'm':
                return '%s.%d' % (self.data(v & 0x1FFF), v >> 13)
            if a in self.over:
                return self.expression(self.over[a])
            return self.data(v)
        text, n = spc700.decode(self.m.mem, a, name)
        return text, n

    def is_dsp(self, a, op):
        """A DSP register's number: put in Y for WriteDsp, or in DSP_ADDRESS."""
        mem = self.m.mem
        if op == 0x8F:
            return mem[a + 2] == 0xF2
        write = next(r['address'] for r in self.m.routines if r['name'] == 'WriteDsp')
        calls = [k for k in (a + 2, a + 4) if mem[k] in (0x3F, 0x5F) and self.m.word(k + 1) == write]
        return op == 0x8D and bool(calls)

    def routine(self, r):
        out = [''] + ['; ' + l if l else ';' for l in self.headers[r['address']]] + [r['name'] + ':']
        a, end = r['address'], r['address'] + r['size']
        while a < end:
            if a in self.labels:
                l = self.labels[a]
                if l['comment']:
                    out += ['    ' + c for c in comment(l['comment'], 84)]
                out.append('.%s:' % l['name'])
            text, n = self.instruction(a, r)
            out.append('    ' + text)
            a += n
        return out

    def file(self, name):
        out = ['; %s' % l if l else ';' for l in self.tops[name]]
        out[0] = out[0].replace('.c:', '.asm:')
        at = None
        for r in self.m.routines:
            if r['file'] == name:
                if r['address'] != at:
                    out += ['', 'org !AT_%s' % r['name']]
                out += self.routine(r)
                at = r['address'] + r['size']
        return out

    def table(self, t):
        a, words = t['address'], self.m.word
        out = ['', '; %s: %s.' % (t['name'], t['what']), t['name'] + ':']
        if t['kind'] == 'bytes':
            return out + ['    incbin "%s.bin"' % t['name']]
        if t['kind'] == 'words':
            vals = [words(a + k) for k in range(0, t['size'], 2)]
            starts = {x['address']: x['name'] for x in self.m.tables}
            return out + ['    dw ' + ('!NOTHING' if v == 0 else self.m.entry[v]['name'] if v in self.m.entry else starts[v])
                          for v in vals]
        vals = self.m.mem[a:a + t['size']]
        for v in vals:
            if t['kind'] == 'direct':
                out.append('    db ' + self.data(v))
            else:
                n = v if v in self.dsp else v & 0x0F
                out.append('    db !%s' % self.dsp[n] + ('+%d' % (v - n) if v != n else ''))
        return out

    def files(self):
        m = self.m
        names = []
        for r in m.routines:
            if r['file'] not in names:
                names.append(r['file'])
        out = {n + '.asm': self.file(n) for n in names}

        t = ['; tables.asm: the driver\'s tables. The numbers and sequences are cut from the user\'s own',
             '; copy of the game; the lists of routines and registers are written out.', '',
             'org !AT_%s' % m.tables[0]['name']]
        for x in m.tables:
            t += self.table(x)
        out['tables.asm'] = t

        inc = ['; names.inc: the memory, registers and places the driver\'s source names.', '',
               '; The hardware registers.']
        def define(rows, width):
            return ['!%s = $%0*X ; %s' % (r['name'], width, r['address'], r['what']) for r in rows]
        inc += define(m.io, 2) + ['', '; The DSP\'s registers.'] + define(spcmap.rows('dsp.csv'), 2)
        inc += ['', '; Zero page.']
        inc += define([r for r in m.ram if r['address'] < 0x100], 2)
        inc += ['', '; Page one.'] + define([r for r in m.ram if 0x100 <= r['address'] < 0x200], 4)
        inc += ['', '; Tables, songs and effects the S-CPU loads.'] + define(
            [r for r in m.ram if 0x200 <= r['address'] < 0xFC00], 4)
        inc += ['', '; The per-track words, by the track\'s offset.'] + define(
            [r for r in m.ram if r['address'] >= 0xFC00], 4)
        inc += ['', '; A list\'s entry for nothing.', '!NOTHING = 0', '', '; Where each run of routines starts.']
        runs = []
        for lines in out.values():
            runs += [l.split('!AT_')[1] for l in lines if l.startswith('org ')]
        at = {r['name']: r['address'] for r in m.routines + m.tables}
        inc += ['!AT_%s = $%04X' % (n, at[n]) for n in sorted(runs, key=at.get)]
        out['names.inc'] = inc

        out['driver.asm'] = [
            '; driver.asm: the sound driver, as the S-CPU loads it to $0200 of the sound processor\'s',
            '; memory (C3:0748 holds its length and then its bytes, in both versions of the game).',
            '; python3 tools/som/spcbuild.py assembles it and compares.', '',
            'arch spc700', 'norom', '', 'incsrc "names.inc"', ''] + [
            'incsrc "%s.asm"' % n for n in names] + ['incsrc "tables.asm"']
        return {n: '\n'.join(l) + '\n' for n, l in out.items()}


def main(argv):
    files = Emitter().files()
    os.makedirs(ASM, exist_ok=True)
    old = {os.path.basename(p): open(p).read() for p in glob.glob(os.path.join(ASM, '*'))}
    if '--check' in argv:
        bad = sorted(n for n in set(old) | set(files) if old.get(n) != files.get(n))
        print('assembly: %s' % ('up to date' if not bad else 'differs: ' + ' '.join(bad)))
        return 1 if bad else 0
    for n in set(old) - set(files):
        os.remove(os.path.join(ASM, n))
    for n, s in files.items():
        open(os.path.join(ASM, n), 'w').write(s)
    print('%d files, %d lines' % (len(files), sum(s.count('\n') for s in files.values())))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
