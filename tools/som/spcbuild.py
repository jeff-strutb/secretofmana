#!/usr/bin/env python3
"""spcbuild.py: assembles the sound driver and compares it with the game's bytes.

    spcbuild.py

Cuts the tables that are incbin from the user's ROM into build/som/spc/data,
assembles asm/som/sound/driver/driver.asm with asar over an image of zeros
and again over one of ones, so that a byte no line of the source sets shows
up, and compares both with the 0x1398 bytes at C3:074A. It also checks that
the source is what spcemit.py writes from the map, the names and the headers
above the C; that it is symbolic: no hexadecimal number outside an immediate, and no data
typed in; and that src/som/sound/driver/driver.h gives the names the same
addresses as config/som/spc.
"""
import json, os, re, subprocess, sys

import rom, spcemit, spcmap

ASAR = os.path.join(rom.BUILD, 'asar')
DATA = os.path.join(spcmap.BUILD, 'data')


def assemble(m, fill):
    out = os.path.join(spcmap.BUILD, 'driver_%02x.bin' % fill)
    open(out, 'wb').write(bytes([fill]) * 0x10000)
    p = subprocess.run([ASAR, '--no-title-check', '--fix-checksum=off', '-I' + DATA,
                        os.path.join(spcemit.ASM, 'driver.asm'), out], capture_output=True, text=True)
    if p.returncode or p.stderr:
        print(p.stdout + p.stderr)
    if p.returncode:
        raise SystemExit('spcbuild.py: asar stopped')
    return open(out, 'rb').read()


def raw(m):
    """Lines of the source that are not symbolic."""
    out = []
    for name in sorted(os.listdir(spcemit.ASM)):
        if not name.endswith('.asm'):
            continue
        for i, line in enumerate(open(os.path.join(spcemit.ASM, name)), 1):
            text = line.split(';')[0]
            if re.search(r'(?<!#)\$[0-9A-Fa-f]', text) or re.match(r'\s+d[bw]\s.*(?<![\w+-])\d', text):
                out.append('%s:%d: %s' % (name, i, text.strip()))
    return out


def header_names(m):
    """Names whose address in driver.h is not the one in config/som/spc."""
    s = open(os.path.join(spcemit.SRC, 'driver.h')).read()
    have = {n: int(v, 16) for n, v in re.findall(r'\b(\w+)\s*=\s*0x([0-9A-Fa-f]+)', s)}
    return [r['name'] for r in m.ram + m.io + m.tables + spcmap.rows('dsp.csv') if have.get(r['name']) != r['address']]


def main():
    m = spcmap.Map()
    os.makedirs(DATA, exist_ok=True)
    for t in m.tables:
        if t['kind'] == 'bytes':
            open(os.path.join(DATA, t['name'] + '.bin'), 'wb').write(m.mem[t['address']:t['address'] + t['size']])
    zeros, ones = assemble(m, 0), assemble(m, 0xFF)
    lo, hi = spcmap.IMAGE, spcmap.IMAGE_END
    diff = [a for a in range(lo, hi) if not zeros[a] == ones[a] == m.mem[a]]
    stray = [a for a in range(0x10000) if not lo <= a < hi and (zeros[a] != 0 or ones[a] != 0xFF)]
    for a in (diff + stray)[:20]:
        print('$%04X: %02X/%02X, the game has %02X' % (a, zeros[a], ones[a], m.mem[a]))
    bad = raw(m)
    for b in bad:
        print('not symbolic: ' + b)
    names = header_names(m)
    if names:
        print('driver.h differs from config/som/spc: ' + ' '.join(names))
    stale = spcemit.main(['--check'])
    print('sound driver: %d bytes, %d differing, %d outside it; %d lines not symbolic' % (
        hi - lo, len(diff), len(stray), len(bad)))
    json.dump({'asm_bytes': hi - lo, 'asm_diff': len(diff) + len(stray)}, open(os.path.join(spcmap.BUILD, 'asm.json'), 'w'))
    return 1 if diff or stray or bad or names or stale else 0


if __name__ == '__main__':
    sys.exit(main())
