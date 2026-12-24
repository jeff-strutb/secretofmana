#!/usr/bin/env python3
"""Looks for variables of the game that can change and are not marked KEEP or KEEP_HERE (src/system/kept.h), and for pointers in those marked
KEEP that no KEPT_LINK, KEPT_LINKS or KEPT_VIEWS names. On macOS.

  check_kept.py                    each one is marked, or is in the list below, and each pointer named; exits 1 if not
  check_kept.py --at BYTE PROGRAM  which variable lies there: for what PROGRAM, a build for macOS, says when run with --ahead-check;
                                   with --here, where that says "the run's own state"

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
    ('save/quick_save.c', None, "the real update's alone, and of this run"),
    ('save/save.c', {'written', 'write_later'}, 'the file, and what is still to go into it'),
    ('system/language.c', {'japanese', 'wanted'}, "what the player chose, and what follows from the game's own language, anew in every step"),
    ('data/data.c', None, 'read once, and which of it is used is set anew in every step'),
    ('plus/plus_data.c', None, "made anew in every step that finds it is another game's"),
    ('plus/art.c', None, 'made with that data'),
    ('plus/quick_draw.c', None, 'drawing'),
    ('system/main.c', {'begin.begun'}, "the real update's alone"),
    ('video/video.c', {'sets', 'maps', 'tiles_given'}, 'made once; video_open() has the tiles themselves kept'),
    ('video/painting.c', None, 'drawing'),
    ('video/jpeg.c', None, 'drawing: a table worked out once'),
    ('video/video.c', {'frame'}, 'worked out anew for each picture'),
    ('net/', None, "the network game's own: what it keeps lies around the game's state, not in it"),
    ('video/video.c', {'quiet', 'shown'}, 'what the engine has been told'),
    ('audio/sound.c', {'held', 'turn_links_in.d'}, "the real update's alone"),
    ('engine/views.c', {'offset', 'in_place'}, "this machine's picture, made anew for each"),
    # large, and filled anew in each call before it is read
    ('engine/map_rooms.c', {'walk_from.waiting', 'find_entered.marks', 'find_screens.been', 'find_screens.waiting', 'find_screens.noted',
                            'find_empty.counts', 'find_cover.counts', 'decide_the_rest.waiting', 'find_cover.walked', 'find_loops.inside',
                            'walk_inside.been', 'walk_inside.waiting', 'hang_loose.been', 'seen_times', 'seen_twice', 'kind_numbers',
                            'find_beyond.kinds'}, 'working memory'),
    ('engine/map_rooms.c', {'find_beyond.asked', 'find_beyond.made'}, 'the last answer, used only for the very same question'),
    ('engine/map_beyond.c', None, 'working memory, filled anew for each map that is made'),
]


def variables(file):
    """(name, section) of each variable that can change, in an object or a program."""
    out = subprocess.run(['nm', '-n', '-m', str(file)], capture_output=True, text=True, check=True).stdout
    for line in out.splitlines():
        m = re.match(r'([0-9a-f]+) \((?:__DATA,)?(__data|__bss|__common|common|som_kept|som_here)\) .*?_?(\S+)$', line)
        if m and not re.match(r'ltmp\d+$', m[3]):
            yield int(m[1], 16), m[2], line.split()[-1].removeprefix('_')


def allowed(source, name):
    return any(source.startswith(where) and (names is None or name in names) for where, names, _ in NOT_KEPT)


def debug_entries(file):
    """What the compiler tells of an object's variables and types: the entries by their places, each with its kind, attributes and children."""
    out = subprocess.run(['dwarfdump', '--debug-info', str(file)], capture_output=True, text=True, check=True).stdout
    entries, above, entry = {}, [], None
    for line in out.splitlines():
        if m := re.match(r'(0x[0-9a-f]+):(\s+)(?:DW_TAG_(\w+)|NULL)', line):
            deep = len(m[2])
            while above and above[-1][0] >= deep:
                above.pop()
            entry = {'kind': m[3], 'children': []} if m[3] else None
            if entry:
                entries[int(m[1], 16)] = entry
                if above:
                    above[-1][1]['children'].append(entry)
                above.append((deep, entry))
        elif entry is not None and (m := re.match(r'\s+DW_AT_(name|type|location)\s+\((.*)\)\s*$', line)):
            entry[m[1]] = int(re.search(r'0x[0-9a-f]+', m[2])[0], 16) if m[1] == 'type' else m[2].strip('"')
    return entries


def pointers_in(entries, place, name):
    """The pointers in what has the type at this place, each as `name.member[].member`."""
    found = entries.get(place, {'kind': None})
    if found['kind'] == 'pointer_type':
        return {name}
    if found['kind'] in ('structure_type', 'union_type'):
        return {p for member in found['children'] if member['kind'] == 'member'
                for p in pointers_in(entries, member.get('type'), f"{name}.{member.get('name', '')}")}
    return pointers_in(entries, found.get('type'), name + '[]' * (found['kind'] == 'array_type')) if 'type' in found else set()


def pointers_kept(made):
    kept = {at for at, section, _ in variables(made) if section == 'som_kept'}
    entries = debug_entries(made)
    for entry in entries.values():
        at = re.search(r'DW_OP_addr (0x[0-9a-f]+)', entry.get('location', '')) if entry['kind'] == 'variable' else None
        if at and int(at[1], 16) in kept:
            yield from pointers_in(entries, entry.get('type'), entry['name'])


def is_named(pointer, source):
    """Whether a KEPT_ line of the file, or of the one for the state in `g`, has it: itself, or for KEPT_VIEWS all that it is in."""
    for text in (source.read_text(), (SOURCES / 'system/state_links.c').read_text()):
        for kind, first, member in re.findall(r'KEPT_(LINKS?|VIEWS)\(([^,()]+)(?:, ([^()]+))?\);', text):
            named = re.sub(r'\[\d+\]', '[]', f'{first}[].{member}' if member else first)
            if re.sub(r'(\[\])+$', '', pointer) == named or (kind == 'VIEWS' and pointer.startswith(named + '.')):
                return True
    return False


def look_through(source, folder):
    """How many are kept in a file, and what is wrong with the others."""
    name = source.relative_to(SOURCES).as_posix()
    made = pathlib.Path(folder) / f"{name.replace('/', '-')}.o"
    subprocess.run(['cc', '-std=gnu11', '-O0', '-gdwarf-4', '-w', '-c', f'-I{SOURCES}', f'-I{ENGINE / "include"}', str(source),
                    '-o', str(made)], check=True)
    kept, forgotten = 0, []
    for _, section, variable in variables(made):
        if section.startswith('som_'):
            kept += 1
        elif not allowed(name, variable):
            forgotten.append(f'{name}: {variable} is not marked KEEP')
    forgotten += [f'{name}: no KEPT_LINK names the pointer {p}' for p in pointers_kept(made) if not is_named(p, source)]
    return kept, forgotten


def check():
    kept, forgotten = 0, set()
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor() as pool:
        jobs = [pool.submit(look_through, source, folder) for source in sorted(SOURCES.rglob('*.c'))]
        for job in jobs:
            count, names = job.result()
            kept += count
            forgotten.update(names)
    for line in sorted(forgotten):
        print(line)
    print(f'{kept} variables kept, {len(forgotten)} forgotten')
    return 1 if forgotten or not kept else 0


def tell(byte, program, piece):
    kept = [(at, name) for at, section, name in variables(program) if section == piece]
    first = kept[0][0]
    at, name = [v for v in kept if v[0] - first <= byte][-1]
    print(f'byte {byte - (at - first)} of {name}')
    return 0


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--at', nargs=2, metavar=('BYTE', 'PROGRAM'))
    a.add_argument('--here', action='store_true')
    a = a.parse_args()
    return tell(int(a.at[0]), a.at[1], 'som_here' if a.here else 'som_kept') if a.at else check()


if __name__ == '__main__':
    sys.exit(main())
