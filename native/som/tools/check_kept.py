#!/usr/bin/env python3
"""Looks for variables of the game that can change and are not marked KEEP (src/system/kept.h). On macOS, for both versions.

  check_kept.py                    each one is marked, or is in the list below; exits 1 if not
  check_kept.py --at BYTE PROGRAM  which variable lies there: for what PROGRAM, a build for macOS, says when run with --ahead-check

It compiles every file by itself, not optimised, so that each variable has its name. Expects nativeshvc beside this repository, or
where NSHVC_ROOT says."""
import argparse
import os
import pathlib
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

SOURCES = pathlib.Path(__file__).resolve().parents[1] / 'src'
ENGINE = pathlib.Path(os.environ.get('NSHVC_ROOT') or SOURCES.parents[3] / 'nativeshvc')

# What is not marked, and why: a folder or file of src/, and the names in it, or None for all of them.
NOT_KEPT = [
    ('audio/driver/', None, 'the sound driver: on the audio thread, and the game sends it nothing in a step ahead'),
    ('pause/', None, "the pause menu: the real update's alone, or drawing"),
    ('input/bindings.c', None, "the real update's alone"),
    ('input/touch_draw.c', None, 'drawing'),
    ('system/settings.c', None, "the real update's alone"),
    ('data/data.c', None, 'read once'),
    ('system/main.c', {'update.begun'}, "the real update's alone"),
    ('video/video.c', {'sets', 'maps', 'tiles_given'}, 'made once; video_open() has the tiles themselves kept'),
    ('video/video.c', {'frame'}, 'worked out anew for each picture'),
    # large, and filled anew in each call before it is read
    ('engine/map_rooms.c', {'walk_from.waiting', 'find_entered.marks', 'find_screens.been', 'find_screens.waiting', 'find_screens.noted',
                            'find_empty.counts', 'find_cover.counts', 'decide_the_rest.waiting'}, 'working memory'),
]


def variables(file):
    """(name, section) of each variable that can change, in an object or a program."""
    out = subprocess.run(['nm', '-n', '-m', str(file)], capture_output=True, text=True, check=True).stdout
    for line in out.splitlines():
        m = re.match(r'([0-9a-f]+) \((?:__DATA,)?(__data|__bss|__common|common|som_kept)\) .*?_?(\S+)$', line)
        if m and not re.match(r'ltmp\d+$', m[3]):
            yield int(m[1], 16), m[2], line.split()[-1].removeprefix('_')


def allowed(source, name):
    return any(source.startswith(where) and (names is None or name in names) for where, names, _ in NOT_KEPT)


def look_through(source, version, folder):
    """How many are kept in a file, and the names of those forgotten."""
    name = source.relative_to(SOURCES).as_posix()
    made = pathlib.Path(folder) / f"{name.replace('/', '-')}.{version}.o"
    subprocess.run(['cc', '-std=gnu11', '-O0', '-w', '-c', f'-DJP={version}', f'-I{SOURCES}', f'-I{ENGINE / "include"}', str(source),
                    '-o', str(made)], check=True)
    kept, forgotten = 0, []
    for _, section, variable in variables(made):
        if section == 'som_kept':
            kept += 1
        elif not allowed(name, variable):
            forgotten.append(f'{name}: {variable}')
    return kept, forgotten


def check():
    kept, forgotten = 0, set()
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor() as pool:
        jobs = [pool.submit(look_through, source, version, folder) for version in (0, 1) for source in sorted(SOURCES.rglob('*.c'))]
        for job in jobs:
            count, names = job.result()
            kept += count
            forgotten.update(names)
    for line in sorted(forgotten):
        print(line + ' is not marked KEEP')
    print(f'{kept} variables kept in the two versions, {len(forgotten)} forgotten')
    return 1 if forgotten or not kept else 0


def tell(byte, program):
    kept = [(at, name) for at, section, name in variables(program) if section == 'som_kept']
    first = kept[0][0]
    at, name = [v for v in kept if v[0] - first <= byte][-1]
    print(f'byte {byte - (at - first)} of {name}')
    return 0


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--at', nargs=2, metavar=('BYTE', 'PROGRAM'))
    a = a.parse_args()
    return tell(int(a.at[0]), a.at[1]) if a.at else check()


if __name__ == '__main__':
    sys.exit(main())
