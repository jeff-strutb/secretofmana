#!/usr/bin/env python3
"""Makes assets/game.dat, the game's data, from your own cartridges' ROMs.

    python3 tools/convert.py [US_ROM [JP_ROM [PATCH]]]

The first is Secret of Mana (USA), which the game plays by. The second, Seiken Densetsu 2 (Japan), adds the Japanese texts and the whole
of the title's picture; without it the game is in English alone. The third, "SoM Turbo.231108.zps", is the patch of the hack "Secret of
Mana, Turbo": its pictures for a "New Game +" and its tidied maps; without it those are as on the cartridge. A file that is not named is
looked for in references/ at the top of the project. Each has to be the pinned one, a ROM 2 MB without a copier's head.

The converter itself is tools/convert, in C, because the Builder (builder/) has it inside. This command checks the files, has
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

FILES = {
    'us': ('Secret of Mana (USA).sfc', '8133041a363e3cc68cedef40b49b6d20d03c505d'),
    'jp': ('Seiken Densetsu 2 (Japan).sfc', 'b78a9a844d165345631cea1b5246c8fcbcdbc162'),
    'art': ('SoM Turbo.231108.zps', '1399e1250c0011c974fe546fc03fa3ce6d870326'),
}
WITHOUT = {'jp': 'the game will be in English alone', 'art': 'a "New Game +" will have the pictures of the cartridge'}


def check_file(version, path):
    name, digest = FILES[version]
    try:
        with open(path, 'rb') as file:
            data = file.read()
    except OSError as error:
        sys.exit('the file cannot be read: %s' % error)
    if hashlib.sha1(data).hexdigest() != digest:
        sys.exit('%s is not the %s that this converter knows' % (path, name))


def run(*command):
    try:
        done = subprocess.run(command)
    except OSError as error:
        sys.exit('%s cannot be run: %s' % (command[0], error))
    if done.returncode:
        sys.exit(1)


def main(arguments):
    if len(arguments) > len(FILES) or any(argument.startswith('-') for argument in arguments):
        sys.exit(__doc__.strip())
    files = {}
    for place, (version, (name, _)) in enumerate(FILES.items()):
        given = len(arguments) > place
        path = arguments[place] if given else os.path.join(PORT, '..', '..', 'references', name)
        if version in WITHOUT and not given and not os.path.exists(path):
            print('there is no %s: %s' % (name, WITHOUT[version]))
            continue
        check_file(version, path)
        files[version] = path
    os.makedirs(os.path.dirname(OUTPUT), exist_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        lists, converter = os.path.join(folder, 'lists.c'), os.path.join(folder, 'convert')
        run(sys.executable, os.path.join(TOOLS, 'lists.py'), lists)
        run(os.environ.get('CC', 'cc'), '-std=gnu11', '-O2', '-Wall', '-Wextra', '-I', CONVERTER,
            *sorted(glob.glob(os.path.join(CONVERTER, '*.c'))), lists, '-o', converter)
        whole = b''
        for version, path in files.items():
            made = os.path.join(folder, version + '.dat')
            if version == 'art':
                run(converter, version, files['us'], made, os.path.join(folder, 'us.dat'), path)
            else:
                run(converter, version, path, made)
            with open(made, 'rb') as file:
                whole += file.read()
    with open(OUTPUT + '.new', 'wb') as file:   # the American version's first, the others right behind it
        file.write(whole)
    os.replace(OUTPUT + '.new', OUTPUT)
    print('%s: %d bytes' % (os.path.relpath(OUTPUT), os.path.getsize(OUTPUT)))


if __name__ == '__main__':
    main(sys.argv[1:])
