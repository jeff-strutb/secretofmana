#!/usr/bin/env python3
"""Makes assets/game.dat, the game's data, from your own cartridge's ROM.

    python3 tools/convert.py us [ROM]       Secret of Mana (USA)
    python3 tools/convert.py jp [ROM]       Seiken Densetsu 2 (Japan)

Without ROM the file is looked for in references/ at the top of the project. It has to be the pinned dump, 2 MB without a
copier's head.

The converter itself is tools/convert, in C, because the Builder (builder/) has it inside. This command checks the ROM, has
tools/lists.py write what the sources say the data is, compiles both with the C compiler (CC, or cc) and runs it.
"""
import glob
import hashlib
import os
import subprocess
import sys
import tempfile

TOOLS = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(TOOLS)
CONVERTER = os.path.join(TOOLS, 'convert')
OUTPUT = os.path.join(PORT, 'assets', 'game.dat')

ROMS = {
    'us': ('Secret of Mana (USA).sfc', '8133041a363e3cc68cedef40b49b6d20d03c505d'),
    'jp': ('Seiken Densetsu 2 (Japan).sfc', 'b78a9a844d165345631cea1b5246c8fcbcdbc162'),
}


def check_rom(version, path):
    name, digest = ROMS[version]
    try:
        with open(path, 'rb') as file:
            data = file.read()
    except OSError as error:
        sys.exit('the ROM cannot be read: %s' % error)
    if hashlib.sha1(data).hexdigest() != digest:
        sys.exit('%s is not the ROM of %s that this converter knows' % (path, os.path.splitext(name)[0]))


def run(*command):
    try:
        done = subprocess.run(command)
    except OSError as error:
        sys.exit('%s cannot be run: %s' % (command[0], error))
    if done.returncode:
        sys.exit(1)


def main(arguments):
    if not 1 <= len(arguments) <= 2 or arguments[0] not in ROMS:
        sys.exit(__doc__.strip())
    version = arguments[0]
    rom = arguments[1] if len(arguments) == 2 else os.path.join(PORT, '..', '..', 'references', ROMS[version][0])
    check_rom(version, rom)
    os.makedirs(os.path.dirname(OUTPUT), exist_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        lists, converter = os.path.join(folder, 'lists.c'), os.path.join(folder, 'convert')
        run(sys.executable, os.path.join(TOOLS, 'lists.py'), lists)
        run(os.environ.get('CC', 'cc'), '-std=gnu11', '-O2', '-Wall', '-Wextra', '-I', CONVERTER,
            *sorted(glob.glob(os.path.join(CONVERTER, '*.c'))), lists, '-o', converter)
        run(converter, version, rom, OUTPUT + '.new')
    os.replace(OUTPUT + '.new', OUTPUT)
    print('%s: %d bytes' % (os.path.relpath(OUTPUT), os.path.getsize(OUTPUT)))


if __name__ == '__main__':
    main(sys.argv[1:])
