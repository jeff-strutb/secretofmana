#!/usr/bin/env python3
"""Writes lists.c for the converter (tools/convert/lists.h): what src/data/tables.h, src/data/sets.inc, src/video/video.h, the lists
src/actor/routines_*.inc and tables.csv, links.csv and routines.csv beside this file say, for both versions.

    python3 tools/lists.py OUTPUT

tools/convert.py and the Builder's build.sh run it before they compile the converter.
"""
import csv
import math
import os
import re
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(os.path.dirname(TOOLS), 'src')

NATIVE_SIZES = {'u8': 1, 's8': 1, 'u16le': 2, 's16le': 2, 'u24le': 3, 'u32le': 4, 's32le': 4,
                'DataLink': 3, 'DataWideLink': 4, 'ScreenPlace': 4}
NEED_A_WALKER = ('DataLink', 'DataWideLink', 'ScreenPlace')
TABLE_SIZES = {'made': 0, 'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u24': 3}
MOST_SETS = 0xFF


class Stop(Exception):
    """The lists cannot be made."""


def read_source(*path):
    with open(os.path.join(SOURCE, *path), encoding='utf-8') as file:
        return file.read()


def read_rows(name):
    with open(os.path.join(TOOLS, name), encoding='utf-8', newline='') as file:
        return list(csv.DictReader(file))


def plain_code(text, jp, where):
    """C without comments, and with the lines that are for this version."""
    text = re.sub(r'/\*.*?\*/|//[^\n]*', ' ', text, flags=re.DOTALL)
    lines, shown = [], []
    for line in text.split('\n'):
        order = re.sub(r'\s+', ' ', line.strip()).replace('# ', '#')
        if order in ('#if JP', '#if !JP'):
            shown.append(jp == (order == '#if JP'))
        elif order == '#else' and shown:
            shown[-1] = not shown[-1]
        elif order == '#endif' and shown:
            shown.pop()
        elif all(shown):
            lines.append(line)
    if shown:
        raise Stop('%s: an #if without its #endif' % where)
    return '\n'.join(lines)


def read_fields(jp):
    """The fields of DataTables in their order, each with the type it points to and how many of them make one entry:
    1 for `const u8 *a, *b`, 32 for `const u8 (*a)[4][8]`."""
    body = re.search(r'typedef struct DataTables\s*\{(.*?)\}\s*DataTables\s*;', read_source('data', 'tables.h'), re.DOTALL)
    if body is None:
        raise Stop('tables.h: DataTables is not there')
    fields = {}
    for line in plain_code(body.group(1), jp, 'tables.h').split(';'):
        line = line.strip()
        if not line:
            continue
        field = (re.fullmatch(r'const\s+(?:struct\s+)?(\w+)\s*((?:\*\s*\w+\s*,\s*)*\*\s*\w+)()', line)
                 or re.fullmatch(r'const\s+(?:struct\s+)?(\w+)\s*\(\s*\*\s*(\w+)\s*\)\s*((?:\[\s*\d+\s*\]\s*)+)', line))
        if field is None:
            raise Stop('tables.h: "%s" is no field the converter knows' % line)
        together = math.prod(int(number) for number in re.findall(r'\d+', field.group(3)))
        for name in re.findall(r'\w+', field.group(2)):
            if name in fields:
                raise Stop('tables.h: two fields %s' % name)
            fields[name] = field.group(1), together
    return fields


def read_sets(jp):
    names = re.findall(r'DATA_SET\(\s*(\w+)\s*\)', plain_code(read_source('data', 'sets.inc'), jp, 'sets.inc'))
    if len(set(names)) != len(names) or len(names) >= MOST_SETS:
        raise Stop('sets.inc: a set is there twice, or there are too many')
    return names


def read_enum(name):
    """The names of an enum of video.h, which count from 0."""
    body = re.search(r'typedef enum %s\s*\{([^}]*)\}' % name, read_source('video', 'video.h'))
    values = re.sub(r'/\*.*?\*/', ' ', body.group(1), flags=re.DOTALL) if body else '='
    if '=' in values:
        raise Stop('video.h: the enum %s is not there, or gives numbers of its own' % name)
    return [value.strip() for value in values.split(',') if value.strip()][:-1]     # the last one is their count


def read_routine_names(jp):
    """All routines the data can name; the number of each is its place here and one."""
    names = []
    folder = os.path.join(SOURCE, 'actor')
    for file in sorted(os.listdir(folder)):
        if re.fullmatch(r'routines_.*\.inc', file):
            code = plain_code(read_source('actor', file), jp, file)
            names += re.findall(r'\b(?:ROUTINE|TEST|CHOICE)\(\s*(\w+)\s*\)', code)
    twice = sorted({name for name in names if names.count(name) > 1})
    if twice:
        raise Stop('routines_*.inc: twice in the lists: %s' % ', '.join(twice))
    return names


def read_tables(version):
    tables = {}
    for row in read_rows('tables.csv'):
        name, kind, count, place = row['name'], row['type'], int(row['count']), row[version]
        if name in tables:
            raise Stop('tables.csv: %s is there twice' % name)
        if kind not in TABLE_SIZES or count < 1:
            raise Stop('tables.csv: %s: %s,%d is no form of a table' % (name, kind, count))
        if not re.fullmatch(r'' if kind == 'made' else r'[0-9A-F]{6}(\+[0-9A-F]+)?', place):
            raise Stop('tables.csv: %s: "%s" is no address, or it is made and has one' % (name, place))
        block, _, offset = place.partition('+')
        tables[name] = (TABLE_SIZES[kind], count, int(block, 16) if offset else -1, int(offset or block or '0', 16))
    return tables


def read_links(version):
    tables = {}
    last = None
    for row in read_rows('links.csv'):
        name, place = row['table'], row[version]
        if name != last and name in tables:
            raise Stop('links.csv: the rows of %s do not stand together' % name)
        last = name
        links = tables.setdefault(name, [])
        if int(row['index']) != len(links) or links and links[0][0] != row['set']:
            raise Stop('links.csv: %s: the numbers do not go up from 0, or the rows have several sets' % name)
        if place != '-' and not re.fullmatch(r'[0-9A-F]{6}', place):
            raise Stop('links.csv: %s: "%s" is no address' % (row['entry'], place))
        links.append((row['set'], -1 if place == '-' else int(place, 16)))
    return tables


def read_routines(version, names):
    """Every routine of the reference: by its address its name, and the bytes it takes. Two addresses can have one name:
    the native game has one function for both."""
    numbers = {name: i + 1 for i, name in enumerate(names)}
    routines = {}
    for row in read_rows('routines.csv'):
        if not row[version]:
            continue
        at, size = int(row[version], 16), int(row[version + '_bytes'] or 0)
        known = row['name'], 0 if row['empty'] else numbers.get(row['name'], -1)
        before = routines.setdefault(at, (known, size))
        if before[0] != known:
            raise Stop('routines.csv: two routines at %06X' % at)
        routines[at] = known, max(size, before[1])
    return sorted(routines.items())


def write_version(version):
    jp = version == 'jp'
    fields, sets, names = read_fields(jp), read_sets(jp), read_routine_names(jp)
    tables, links, tile_sets = read_tables(version), read_links(version), read_enum('TileSet')
    routines = read_routines(version, names)
    named = tables.keys() | links.keys()
    for wrong, message in ((tables.keys() & links.keys(), 'in tables.csv and in links.csv'), (named - fields.keys(), 'not in tables.h'),
                           (fields.keys() - named, 'neither in tables.csv nor in links.csv')):
        if wrong:
            raise Stop('tables that are %s: %s' % (message, ', '.join(sorted(wrong))))

    lines, counts = [], []

    def write(kind, name, rows):
        lines.append('static const %s%s_%s[] = {' % (kind, version, name))
        lines.extend('    %s,' % row for row in rows)
        lines.append('};')
        counts.append(len(rows))

    write('ListField ', 'fields', ['{ "%s", %d, %d }' % (name, NATIVE_SIZES.get(kind, 1) * together, kind in NEED_A_WALKER)
                                   for name, (kind, together) in fields.items()])
    write('ListTable ', 'tables', ['{ "%s", %d, %d, %s, 0x%X }' % (name, size, count, block if block < 0 else '0x%X' % block, at)
                                   for name, (size, count, block, at) in tables.items()])
    write('ListLink ', 'links', ['{ "%s", "%s", %s }' % (name, into, to if to < 0 else '0x%X' % to)
                                 for name, rows in links.items() for into, to in rows])
    write('ListRoutine ', 'routines', ['{ 0x%X, %d, %d, "%s" }' % (at, size, number, name) for at, ((name, number), size) in routines])
    for name, entries in (('sets', sets), ('tile_sets', tile_sets), ('routine_names', names)):
        write('char *const ', name, ['"%s"' % entry for entry in entries])
    whole = '    { %s,\n      %s }' % (', '.join('%s_%s' % (version, name) for name in (
        'fields', 'tables', 'links', 'routines', 'sets', 'tile_sets', 'routine_names')), ', '.join(map(str, counts)))
    return lines, whole


def main(arguments):
    if len(arguments) != 1:
        raise Stop(__doc__.strip())
    us, jp = write_version('us'), write_version('jp')
    lines = ['/* Made by tools/lists.py. */', '#include "lists.h"', '', *us[0], *jp[0],
             'const Lists som_lists[2] = {', us[1] + ',', jp[1] + ',', '};', '']
    with open(arguments[0], 'w', encoding='utf-8') as file:
        file.write('\n'.join(lines))


if __name__ == '__main__':
    try:
        main(sys.argv[1:])
    except Stop as stop:
        sys.exit(str(stop))
