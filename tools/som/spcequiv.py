#!/usr/bin/env python3
"""spcequiv.py: the sound driver's C against the driver's own bytes.

    spcequiv.py               every routine, 1000 states each
    spcequiv.py --states N    N states each
    spcequiv.py --plant       change one constant in copies of the C, one after the
                              other, show that the check catches each, then check the
                              real C

Each routine's C (src/som/sound/driver) runs against its original bytes in
an SPC700 interpreter on the same made-up states: see spccore.py for what
is compared. The registers that count at the end are the routine's results
in config/som/spc/routines.csv; spcmap.py proves that no caller reads any
other. Routines that never return are run for 40000 accesses. A
code byte is proven when an instruction holding it ran in a state in which
its routine's C agreed, and the routine agreed in every state. The routines
are shared out among four processes. The result goes to
build/som/spc/equiv.json, with the assembly's from the last spcbuild.py.
"""
import glob, json, os, re, shutil, subprocess, sys, time

import rom, spccore, spcmap

SOURCES = os.path.join(rom.ROOT, 'src', 'som', 'sound', 'driver')
WORK = os.path.join(spcmap.BUILD, 'equiv')
PLANTS = [('voices.c', 'pan = pan > 0xFF ? pan : 0;', 'pan = pan > 0xFF ? pan : 1;'),
          ('tracks.c', 'peek_over(3);', 'peek_over(2);'),
          ('effects.c', 'ALL_BUT_ONE = 0xFE,', 'ALL_BUT_ONE = 0xFF,'),
          ('sound_fades.c', '(void)increase(zTemp);', '(void)decrease(zTemp);')]
PROCESSES = 4
# Code behind a test that never holds in the game: address -> bytes, the test's own
# address and the word it looks at. A fade over at most 240 steps moves by at least
# 256/240, so its step is never 0; the check sets it to 0 there, on both sides, to run
# the code behind the test.
SET = {0x1051: (2, 0x104D, 'zTemp'), 0x10AB: (2, 0x10A7, 'zTemp'), 0x110A: (2, 0x1106, 'zTemp')}
ENDS = {'': 0, 'main': 'END_MAIN', 'block': 'END_BLOCK', 'never': 0}


def entries(m):
    """The entry addresses the state maker and the runner know."""
    at = {r['name']: r['address'] for r in m.routines}
    names = 'StartLoop MoveBlocks PollCommand MainLoop PlaySong PlayEffect ReceiveTransfer TurnLfo'.split()
    return 'enum { %s };' % ', '.join('%sAt = 0x%04X' % (n, at[n]) for n in names)


def glue(m):
    """The C between the runner's registers and each routine's parameters."""
    out = []
    table = []
    for r in m.routines:
        args = []
        held = [w for w in r['args'].split() if w.startswith('&x')]
        for w in r['args'].split():
            if w not in ('y.0',):       # Y is always 0 there: the C has no parameter for it
                args.append('&x' if w in held else 'in->' + w.split('.')[0])
        body, out_regs, call = [], '', '%s(%s)' % (r['name'], ', '.join(args))
        if held:
            body.append('u8 x = in->x;')
            out_regs = 'x'
        end = 'return %s;' % (ENDS[r['ends']] or 'END_RETURN')
        ret = r['returns']
        if ret == '':
            body.append(call + ';')
        elif ret == 'a':
            body.append('out->a = %s;' % call)
            out_regs += 'a'
        elif ret == 'slot':
            body += ['out->y = %s;' % call, 'if (out->y == EFFECT_LEFT_ALONE) return END_OUTER;']
            out_regs += 'y'
        else:
            end = 'return %s ? %s : END_RETURN;' % (call, 'END_MAIN' if ret == 'restart' else 'END_OUTER')
        if held:
            body.append('out->x = x;')
        if r['ends'] == 'never':
            end = ''
        out.append('static int call_%04X(Cpu *in, Cpu *out)\n{\n    (void)in; (void)out;\n    %s\n}\n' % (
            r['address'], '\n    '.join(body + ([end] if end else []))))
        table.append('    { 0x%04X, %d, "%s", call_%04X, "%s", "%s", "%s", %s, %d },' % (
            r['address'], r['size'], r['name'], r['address'], r['args'], out_regs, r['keeps'].replace(' ', ''),
            ENDS[r['ends']], r['ends'] == 'never'))
    return '\n'.join(out) + '\nstatic const Routine routines[] = {\n%s\n};\n' % '\n'.join(table)


def build(m, plant=None):
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)
    for f in glob.glob(os.path.join(SOURCES, '*.[ch]')):
        s = open(f).read()
        if plant and os.path.basename(f) == plant[0]:
            if s.count(plant[1]) != 1:
                raise SystemExit('spcequiv.py: nothing to plant in %s' % plant[0])
            s = s.replace(plant[1], plant[2])
        open(os.path.join(WORK, os.path.basename(f)), 'w').write(s)
    open(os.path.join(WORK, 'runner.c'), 'w').write(spccore.SOURCE.replace('@ENTRIES@', entries(m)).replace('@ROUTINES@', glue(m))
        .replace('@SETS@', ', '.join('{ 0x%04X, %s }' % (at, word) for _, at, word in SET.values())))
    open(os.path.join(WORK, 'driver.bin'), 'wb').write(m.bytes)
    exe = os.path.join(WORK, 'runner')
    p = subprocess.run(['cc', '-std=c11', '-O2', '-Wall', '-Wextra', '-Wno-unused-parameter', '-I', WORK, '-o', exe]
                       + sorted(glob.glob(os.path.join(WORK, '*.c'))), capture_output=True, text=True)
    if p.returncode or p.stderr:
        print(p.stderr)
    if p.returncode:
        raise SystemExit('spcequiv.py: the C does not compile')
    return exe


def run(m, states, plant=None):
    exe = build(m, plant)
    jobs = [subprocess.Popen([exe, os.path.join(WORK, 'driver.bin'), str(states), str(PROCESSES), str(k)],
                             stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True) for k in range(PROCESSES)]
    lines = []
    for p in jobs:
        out, err = p.communicate()
        if p.returncode not in (0, 1):
            raise SystemExit('spcequiv.py: the runner stopped (%d)\n%s%s' % (p.returncode, out[-2000:], err))
        lines += out.splitlines()
    return lines


def main(argv):
    states = int(argv[argv.index('--states') + 1]) if '--states' in argv else 1000
    m = spcmap.Map()
    bad_map = m.problems() + ['%04X %s: callers read %s' % x for x in spcmap.undeclared(m)]
    for b in bad_map:
        print('map: ' + b)
    if '--plant' in argv:
        missed = 0
        for plant in PLANTS:
            print('planted in a copy of %s: %s' % (plant[0], plant[2]))
            caught = [l for l in run(m, states, plant) if l.startswith('FAIL')]
            print('\n'.join('  caught: ' + l for l in caught) if caught else '  not caught')
            missed += not caught
        if missed:
            return 1
        print('without it:')
    t = time.time()
    lines = run(m, states)
    ok, failed, code_ok, used = 0, [], 0, []
    names = {r['address']: r['name'] for r in m.routines}
    for l in lines:
        w = l.split()
        if w[0] == 'FAIL':
            print(l)
        elif w[0] == 'ROUTINE':
            used.append((int(w[3]), names[int(w[1], 16)]))
            if w[2] == '1':
                ok += 1
                code_ok += int(w[4])
            else:
                failed.append(names[int(w[1], 16)])
    bytes_of = {}
    for l in lines:
        if l[:4] in ('RAN ', 'WAYS'):
            for w in l.split()[1:]:
                a, _, v = w.partition(':')
                a = int(a, 16)
                bytes_of[l[:4], a] = bytes_of.get((l[:4], a), 0) | int(v or 1)
    unrun = [a for a in range(spcmap.IMAGE, m.code_end) if ('RAN ', a) not in bytes_of]
    code = sum(r['size'] for r in m.routines)
    print('run only with a value set to 0 before a test: ' + ', '.join(
        '$%04X in %s (%d bytes)' % (a, m.owner(a)['name'], n) for a, (n, _, _) in SET.items()))
    if unrun:
        print('code bytes never run in a passing state: ' + ' '.join('$%04X' % a for a in unrun))
    for (kind, a), v in sorted(bytes_of.items()):
        if kind == 'WAYS' and v != 3:
            print('branch at $%04X in %s: %s' % (a, m.owner(a)['name'], 'never taken' if v == 1 else 'always taken'))
    print('states used: %d, the fewest %d (%s)' % (sum(n for n, _ in used), *min(used)))
    print('routines proven: %d of %d; code bytes proven: %d of %d (%.1f s)' % (
        ok, len(m.routines), code_ok, code, time.time() - t))
    asm = {'asm_bytes': 0, 'asm_diff': spcmap.IMAGE_SIZE}
    path = os.path.join(spcmap.BUILD, 'asm.json')
    if os.path.exists(path):
        asm = json.load(open(path))
    json.dump({'routines': len(m.routines), 'routines_ok': ok, 'code_bytes': code, 'code_bytes_ok': code_ok,
               'code_bytes_set': sum(n for n, _, _ in SET.values()), 'failed': failed, 'asm_bytes': asm['asm_bytes'], 'asm_diff': asm['asm_diff']},
              open(os.path.join(spcmap.BUILD, 'equiv.json'), 'w'), indent=1)
    return 1 if failed or bad_map or unrun else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
