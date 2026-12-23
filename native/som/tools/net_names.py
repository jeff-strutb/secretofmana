#!/usr/bin/env python3
"""Writes into a built program where its variables, functions and tables lie, each by its name (src/net/names.h). A network game needs it: the
state of a running game goes from one machine to another, and what lies where is another matter in each build and on each system.

  net_names.py PROGRAM             fills in the table; the build does it (CMakeLists.txt)
  net_names.py --compare A B       for two programs that were filled in: the names that only one of them has

The names come from what the compilers write for debuggers, so the program is compiled with -g. Strip it afterwards, not before. Reads macOS, iOS,
Linux, Android and Windows programs with dwarfdump or llvm-dwarfdump."""
import argparse
import hashlib
import pathlib
import re
import shutil
import struct
import subprocess
import sys
import tempfile

SOURCES = pathlib.Path(__file__).resolve().parents[1] / 'src'
MARK = b'SOM: names here\0'
TABLE = 'names_table'
HEAD = struct.Struct('<16sIIQ')         # the mark, the names there is room for, the names, the print of the sources
DWARFDUMP = None                        # --dwarfdump; else what there is
NAME = struct.Struct('<QiI')            # as Name in src/net/names.c


def game_print():
    """A number for the sources: two programs with the same one play the same game."""
    told = hashlib.sha256()
    for source in sorted(p for p in SOURCES.rglob('*') if p.suffix in ('.c', '.h', '.inc')):
        told.update(source.relative_to(SOURCES).as_posix().encode() + b'\0' + source.read_bytes().replace(b'\r\n', b'\n') + b'\0')
    return int.from_bytes(told.digest()[:8], 'little')


def entries_of(program):
    """What the compilers tell: each entry with its kind, attributes, the one it is in, and its file."""
    tool = DWARFDUMP or shutil.which('llvm-dwarfdump') or shutil.which('dwarfdump')
    if not tool:
        sys.exit('net_names.py: there is no dwarfdump')
    with tempfile.TemporaryDirectory() as folder:
        reads = str(program)
        if program.read_bytes()[:4] == b'\xcf\xfa\xed\xfe':
            reads = folder + '/names.dSYM'
            subprocess.run(['dsymutil', '--keep-function-for-static', str(program), '-o', reads], check=True, stderr=subprocess.DEVNULL)
        run = subprocess.Popen([tool, '--debug-info', reads], stdout=subprocess.PIPE, text=True)
        entries, above, entry, file = {}, [], None, ''
        wanted = re.compile(r'\s+DW_AT_(name|type|location|low_pc|high_pc|byte_size|abstract_origin|specification|decl_line|count|upper_bound|declaration)'
                            r'\s+\((.*)\)\s*$')
        for line in run.stdout:
            if m := re.match(r'(0x[0-9a-f]+):(\s+)(?:DW_TAG_(\w+)|NULL)', line):
                deep = len(m[2])
                while above and above[-1][0] >= deep:
                    above.pop()
                entry = {'kind': m[3], 'in': []} if m[3] else None
                if entry:
                    entry['unit'] = entry if m[3] == 'compile_unit' else above[0][1] if above else None
                    entries[int(m[1], 16)] = entry
                    if above:
                        above[-1][1]['in'].append(entry)
                    above.append((deep, entry))
            elif entry is not None and (m := wanted.match(line)):
                entry[m[1]] = m[2]
        if run.wait() != 0:
            sys.exit('net_names.py: dwarfdump cannot read the program')
    return entries


def place(text):
    return int(re.match(r'0x[0-9a-f]+', text)[0], 16)


def told(entries, entry, what):
    """An attribute, of the entry itself or of the one it stands for."""
    while entry is not None:
        if what in entry:
            return entry[what]
        other = entry.get('abstract_origin') or entry.get('specification')
        entry = entries.get(place(other)) if other else None
    return None


def size_of(entries, at):
    if not at:
        return 0
    entry = entries[place(at)]
    if 'byte_size' in entry:
        return int(entry['byte_size'], 0)
    if entry['kind'] == 'pointer_type':
        return 8
    if entry['kind'] == 'array_type':
        size = size_of(entries, entry.get('type'))
        for part in entry['in']:
            if part['kind'] == 'subrange_type':
                size *= int(part['count'], 0) if 'count' in part else int(part['upper_bound'], 0) + 1 if 'upper_bound' in part else 0
        return size
    return size_of(entries, entry.get('type'))


def kept_of(program):
    """The addresses of all that is marked KEEP, by the linker's names for them."""
    beside = pathlib.Path(DWARFDUMP).with_name('llvm-nm') if DWARFDUMP else None
    tool = str(beside) if beside and beside.exists() else shutil.which('nm' if sys.platform == 'darwin' else 'llvm-nm') or shutil.which('nm')
    if not tool:
        sys.exit('net_names.py: there is no nm')
    apple = program.read_bytes()[:4] == b'\xcf\xfa\xed\xfe'
    lines = subprocess.run([tool, *(['-m'] if apple else []), str(program)], capture_output=True, text=True, check=True).stdout.splitlines()
    symbols, kept, ends = {}, {}, {}
    for line in lines:
        if m := re.match(r'([0-9a-f]{8,16}) .*?(\S+)$', line):
            name = m[2].removeprefix('_') if apple else m[2]
            if name in ('__start_som_kept', '__stop_som_kept'):     # a variable lies at the same address
                ends[name] = int(m[1], 16)
                continue
            symbols[int(m[1], 16)] = name
            if '__DATA,som_kept' in line:
                kept[int(m[1], 16)] = name
    if len(ends) == 2:
        kept = {at: name for at, name in symbols.items() if ends['__start_som_kept'] <= at < ends['__stop_som_kept']}
    if not kept:
        sys.exit('net_names.py: nothing in the program is marked KEEP')
    return kept


def names_of(program):
    """(name, address, bytes) of all that is the game's."""
    entries = entries_of(program)
    found = {}
    for entry in entries.values():
        if entry['kind'] not in ('variable', 'subprogram') or entry['unit'] is None:
            continue
        file = entry['unit'].get('name', '').strip('"').replace('\\', '/')
        if '/som/src/' not in file:
            continue
        file = file.rsplit('/som/src/', 1)[1]
        name = (told(entries, entry, 'name') or '').strip('"')
        if entry['kind'] == 'variable':
            at = re.fullmatch(r'DW_OP_addr (0x[0-9a-f]+)', told(entries, entry, 'location') or '')
            if not at or not name:
                continue
            address, size = int(at[1], 16), size_of(entries, told(entries, entry, 'type'))
            name = f"{file}:{told(entries, entry, 'decl_line')}:{name}"
        else:
            if 'low_pc' not in entry or not name:
                continue
            address = place(entry['low_pc'])
            end = place(entry['high_pc']) if 'high_pc' in entry else address + 1
            size = end - address if end > address else end
            name = f'{file}:{name}()'
        if address and size:
            found[name] = (address, size)
    there = {address for address, _ in found.values()}
    without = [name for at, name in kept_of(program).items() if at not in there]
    if without:
        sys.exit('net_names.py: no name is found for what is marked KEEP: ' + ', '.join(sorted(without)))
    return found


def hash_of(name):
    """40 bits, never 0."""
    return int.from_bytes(hashlib.sha256(name.encode()).digest()[:5], 'little') or 1


def fill(program):
    found = names_of(program)
    table = [name for name in found if name.endswith(':' + TABLE)]
    if len(table) != 1:
        sys.exit('net_names.py: the program has no table for the names')
    base = found.pop(table[0])[0]
    data = bytearray(program.read_bytes())
    at = data.find(MARK)
    if at < 0 or data.find(MARK, at + 1) >= 0:
        sys.exit('net_names.py: the table for the names is not to be found in the file')
    room = HEAD.unpack_from(data, at)[1]
    hashes = {hash_of(name): name for name in found}
    if len(hashes) != len(found):
        sys.exit('net_names.py: two names come to the same number: change hash_of()')
    if len(found) > room:
        sys.exit(f'net_names.py: {len(found)} names, room for {room}: raise NAMES_MOST in src/net/names.c')
    HEAD.pack_into(data, at, MARK, room, len(found), game_print())
    rows = sorted((address - base, hash_of(name), size) for name, (address, size) in found.items())
    for i, (away, number, size) in enumerate(rows):
        NAME.pack_into(data, at + HEAD.size + i * NAME.size, number, away, size)
    program.write_bytes(data)
    if data[:4] == b'\xcf\xfa\xed\xfe':
        subprocess.run(['codesign', '--force', '--sign', '-', str(program)], check=True, stderr=subprocess.DEVNULL)
    print(f'{program.name}: {len(found)} names')


def compare(one, other):
    names = [names_of(p) for p in (one, other)]
    for mine, theirs, program in ((names[0], names[1], one), (names[1], names[0], other)):
        for name in sorted(mine.keys() - theirs.keys()):
            print(f'only in {program}: {name}')
    for name in sorted(names[0].keys() & names[1].keys()):
        if not name.endswith('()') and names[0][name][1] != names[1][name][1]:
            print(f'{name}: {names[0][name][1]} and {names[1][name][1]} bytes')


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('program', nargs='?', type=pathlib.Path)
    a.add_argument('--compare', nargs=2, type=pathlib.Path)
    a.add_argument('--dwarfdump', help='the program that reads them')
    a = a.parse_args()
    global DWARFDUMP
    DWARFDUMP = a.dwarfdump
    if a.compare:
        compare(*a.compare)
    elif a.program:
        fill(a.program)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
