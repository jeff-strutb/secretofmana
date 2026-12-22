#!/usr/bin/env python3
"""build.py: assembles both images and compares them with the ROMs.

The intake is the ROM with every code byte the map claims, every jump table
and the packed title program inverted; the assembly has to put each one
right. The title program is assembled where it runs, packed with the
game's own scheme and laid back at C7:7C00. A routine is byte exact when
all its bytes are; the image, when all 2 MB are.

    build.py [us|jp]     writes build/som/image.json
"""
import concurrent.futures, json, os, pickle, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import analysis, lz, rom as R  # noqa: E402


def one(ver):
    d = analysis.load()
    c = d[ver]
    back = {b: a for a, b in d['pair'].items()}
    full = bytearray(R.image(ver))
    size = R.TITLE_BANK
    rom = bytes(full[:size])
    packed = len(lz.pack(lz.unpack(rom, R.TITLE_ROM)))
    claim = bytearray(len(full))
    for o in c.ins:
        claim[o:o + c.ins[o][0]] = b'\1' * c.ins[o][0]
    code = sum(claim)
    for t, ts in c.map.tables.items():
        for i, q in enumerate(ts):
            if i not in c.map.unused.get(t, ()) and q in c.input:
                claim[t + 2 * i:t + 2 * i + 2] = b'\1\1'
    base = bytearray(b ^ 0xFF if k else b for b, k in zip(full, claim))
    for i in range(R.TITLE_ROM, R.TITLE_ROM + packed):
        base[i] ^= 0xFF
    p = os.path.join(R.BUILD, 'image_%s.sfc' % ver)
    open(p, 'wb').write(base)
    r = subprocess.run([os.path.join(R.BUILD, 'asar'), '--fix-checksum=off', '-DJP=%d' % (ver == 'jp'), os.path.join(R.BUILD, 'asm', 'all.asm'), p],
                       capture_output=True, text=True)
    out = r.stdout + r.stderr
    if r.returncode:
        return ver, None, out
    got = bytearray(open(p, 'rb').read())
    title = bytes(got[size + 0x8000:size + 0x8000 + len(lz.unpack(rom, R.TITLE_ROM))])
    z = lz.pack(title)
    got[R.TITLE_ROM:R.TITLE_ROM + len(z)] = z
    open(p, 'wb').write(got[:size])
    bad = [i for i in range(len(full)) if got[i] != full[i]]
    badset = set(bad)
    ok = []
    for e in c.entry:
        if not any(o + k in badset for o in c.body[e] for k in range(c.ins[o][0])):
            ok.append(('fn_%06X' % R.addr(e if ver == 'us' else back[e])) if ver == 'us' or e in back else 'fj_%06X' % R.addr(e))
    return ver, {'diff': sum(i < size for i in bad), 'title_diff': sum(i >= size for i in bad), 'code_bytes': code, 'routines_ok': ok,
                 'first': ['%02X:%04X' % (R.addr(i) >> 16, i & 0xFFFF) for i in bad[:40]]}, out


def main():
    vs = [v for v in ('us', 'jp') if v in sys.argv[1:]] or ['us', 'jp']
    p = os.path.join(R.BUILD, 'image.json')
    res = json.load(open(p)) if os.path.exists(p) else {}
    fail = False
    with concurrent.futures.ProcessPoolExecutor(2) as ex:
        for ver, r, out in ex.map(one, vs):
            if r is None:
                print('%s: does not assemble\n%s' % (ver, out[:3000])); fail = True
                res.pop(ver, None)
                continue
            res[ver] = r
            print('%s: %d bytes differ of %d; %d code bytes, %d routines byte exact%s' % (ver, r['diff'], R.TITLE_BANK, r['code_bytes'], len(r['routines_ok']), '  first ' + ' '.join(r['first'][:12]) if r['first'] else ''))
            fail |= bool(r['diff'])
    json.dump(res, open(p, 'w'))
    return fail


if __name__ == '__main__':
    sys.exit(main())
