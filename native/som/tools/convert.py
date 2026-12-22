#!/usr/bin/env python3
"""Makes assets/game.dat, the game's data, from your own cartridge's ROM.

    python3 tools/convert.py us [ROM]       Secret of Mana (USA)
    python3 tools/convert.py jp [ROM]       Seiken Densetsu 2 (Japan)

Without ROM the file is looked for in references/ at the top of the project. It has to be the pinned dump, 2 MB without a
copier's head.

What goes in is said by src/data/tables.h, src/data/sets.inc, tools/tables.csv, tools/links.csv, tools/routines.csv, the lists
src/actor/routines_*.inc and the walkers in tools/formats, whose README.md describes how they and this file work together.

The file (src/data/data.c reads it), numbers with the low byte first: "SOMGDATA", then u32: format, version (0 us, 1 jp), size
of the file, how many tables, sets and routines; place and size of each table in the order of DataTables and of each set in the
order of sets.inc; the place of each routine's name; the names, each with a 0; the contents. Places count from the file's start.
"""
import bisect
import csv
import hashlib
import importlib.util
import math
import os
import re
import struct
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(TOOLS)
SOURCE = os.path.join(PORT, 'src')
OUTPUT = os.path.join(PORT, 'assets', 'game.dat')

MAGIC, FORMAT = b'SOMGDATA', 1
ROMS = {
    'us': ('Secret of Mana (USA).sfc', '8133041a363e3cc68cedef40b49b6d20d03c505d'),
    'jp': ('Seiken Densetsu 2 (Japan).sfc', 'b78a9a844d165345631cea1b5246c8fcbcdbc162'),
}
NO_LINK, NO_WIDE_OFFSET, NO_SET = 0xFFFF, 0xFFFFFF, 0xFF
SIXTEEN_BITS = 0x10000


class Stop(Exception):
    """The conversion cannot go on."""


# ---- reading ----

class Source:
    """Bytes with addresses, and the calls to read them."""

    def __init__(self, data, base, jp, rom=None):
        self.data, self.base, self.jp, self.rom = data, base, jp, rom or self

    def place(self, at, count):
        """Where in `data` the bytes lie."""
        first = at - self.base
        if count < 0 or first < 0 or first + count > len(self.data):
            raise ValueError('%06X: outside of what is read there' % at)
        return first

    def bytes(self, at, count):
        first = self.place(at, count)
        return bytes(self.data[first:first + count])

    def value(self, at, count, signed=False):
        return int.from_bytes(self.bytes(at, count), 'little', signed=signed)

    def u8(self, at):
        return self.value(at, 1)

    def s8(self, at):
        return self.value(at, 1, True)

    def u16(self, at):
        return self.value(at, 2)

    def s16(self, at):
        return self.value(at, 2, True)

    def u24(self, at):
        return self.value(at, 3)

    def ver(self, us, jp):
        return jp if self.jp else us

    @staticmethod
    def near(at, link):
        return at & ~0xFFFF | link

    def unpack(self, at):
        return unpack(self.rom, at)

    def block(self, at, base):
        return Source(self.unpack(at), base, self.jp, self.rom)


class Rom(Source):
    """The cartridge from C00000 on, and behind it the title program, unpacked, at E08000."""
    FIRST = 0xC00000
    PROGRAM_PACKED, PROGRAM = 0xC77C00, 0xE08000

    def __init__(self, data, jp):
        super().__init__(data, self.FIRST, jp)
        self.program = Source(unpack(self, self.PROGRAM_PACKED), self.PROGRAM, jp, self)

    def bytes(self, at, count):
        if at >= self.PROGRAM:
            return self.program.bytes(at, count)
        return super().bytes(at, count)


def unpack(rom, at):
    """The game's packing. A control byte, a 0, the unpacked size with its high byte first; then runs: a byte below 80 is
    followed by that many plus one bytes as they are; one from 80 on is a copy, with its length less 3 above the bits of the
    control byte's mask and the distance less 1 in these and the next byte."""
    masks = (0x1F, 0x0F, 0x07, 0x03, 0x01, 0x00)
    start, control = at, rom.u8(at)
    if control >= len(masks) or rom.u8(at + 1) != 0:
        raise ValueError('%06X: no packed block' % start)
    mask = masks[control]
    size = rom.u8(at + 2) << 8 | rom.u8(at + 3)
    at += 4
    made = bytearray()
    while len(made) < size:
        code = rom.u8(at)
        at += 1
        if code < 0x80:
            made += rom.bytes(at, code + 1)
            at += code + 1
            continue
        distance = ((code & mask) << 8 | rom.u8(at)) + 1
        at += 1
        if distance > len(made):
            raise ValueError('%06X: a copy from before the start of the block at %06X' % (at - 2, start))
        for _ in range(((code & 0x7F) >> mask.bit_length()) + 3):
            made.append(made[-distance])
    if len(made) != size:
        raise ValueError('%06X: the block unpacks to %X bytes and not %X' % (start, len(made), size))
    return bytes(made)


# ---- the parts of game.dat ----

UNREAD, PLAIN, ITEM, ITEM_REST = range(4)       # what is known of each byte of a piece
RUNS = re.compile(rb'\x00+|\x01+|\x02\x03*', re.DOTALL)


class Item:
    """Something rewritten: its native size is known at once, its bytes when all is laid out."""

    def __init__(self, was, size, kind, *values):
        self.was, self.size, self.kind, self.values = was, size, kind, values

    def same(self, other):
        return (self.was, self.kind, self.values) == (other.was, other.kind, other.values)


class Piece:
    """A stretch of bytes; `at` is its address, or None. `whole`: bytes nobody has reported stay."""

    def __init__(self, source, at, data, whole, cartridge):
        self.source, self.at, self.data, self.whole, self.cartridge = source, at, data, whole, cartridge
        self.marks = bytearray(len(data))
        self.items = {}
        self.starts, self.runs = [], []         # after layout: where each run begins; (kind, its native place, its length)

    def end(self):
        return self.at + len(self.data)

    def lay_out(self, place):
        for run in RUNS.finditer(bytes(self.marks)):
            kind = run.group()[0]
            if kind == UNREAD and self.whole:
                kind = PLAIN
            self.starts.append(run.start())
            self.runs.append((kind, place, run.end() - run.start()))
            if kind == PLAIN:
                place += run.end() - run.start()
            elif kind == ITEM:
                place += self.items[run.start()].size
        return place

    def native_place(self, offset):
        number = bisect.bisect_right(self.starts, offset) - 1
        first, (kind, place, _) = self.starts[number], self.runs[number]
        address = self.at + offset
        if kind == PLAIN:
            return place + offset - first
        if kind == UNREAD:
            raise ValueError('a link leads to %06X, which was not read' % address)
        if offset != first or self.items[first].size == 0:
            raise ValueError('a link leads to %06X, which was left out or lies in something rewritten' % address)
        return place

    def kept(self):
        """The runs of its own bytes, as addresses, that are written or stand behind something that is."""
        for first, (kind, _, count) in zip(self.starts, self.runs):
            if kind == PLAIN or kind == ITEM and self.items[first].size:
                yield self.at + first, self.at + first + count


class Part:
    """A set or a table: its pieces one behind the other, and what has been reported of them."""

    def __init__(self, converter, name, walker):
        self.converter, self.name, self.walker = converter, name, walker
        self.pieces = []
        self.addresses, self.placed = [], []    # the pieces that have addresses, by these
        self.size = 0
        self.places = []                        # after layout: where each piece begins

    # -- pieces --
    def put_piece(self, piece):
        self.pieces.append(piece)
        if piece.at is None or not piece.data:
            return
        number = bisect.bisect(self.addresses, piece.at)
        if (number and self.placed[number - 1].end() > piece.at
                or number < len(self.placed) and piece.end() > self.placed[number].at):
            raise ValueError('%s: the bytes from %06X on are put in twice' % (self.name, piece.at))
        self.addresses.insert(number, piece.at)
        self.placed.insert(number, piece)

    def find(self, at):
        number = bisect.bisect(self.addresses, at) - 1
        if number >= 0 and at < self.placed[number].end():
            return self.placed[number]
        return None

    def known(self, at):
        return self.find(at) is not None

    def native_place(self, at):
        piece = self.find(at)
        if piece is None:
            raise ValueError('a link leads to %06X, which is not in %s' % (at, self.name))
        return piece.native_place(at - piece.at)

    # -- reports --
    def plain(self, at, count):
        end = at + count
        while at < end:
            piece = self.find(at)
            if piece is None:
                raise ValueError('%06X: not in %s' % (at, self.name))
            first = at - piece.at
            last = min(end, piece.end()) - piece.at
            if max(piece.marks[first:last]) > PLAIN:
                raise ValueError('%06X: these bytes are read in two ways' % at)
            piece.marks[first:last] = bytes([PLAIN]) * (last - first)
            at = piece.at + last

    def report(self, at, item):
        piece = self.find(at)
        if piece is None or item.was < 1 or at + item.was > piece.end():
            raise ValueError('%06X: not %d bytes of %s' % (at, item.was, self.name))
        first = at - piece.at
        marks = piece.marks[first:first + item.was]
        if marks[0] == ITEM and piece.items[first].same(item):
            return
        if any(marks):
            raise ValueError('%06X: these bytes are read in two ways' % at)
        piece.items[first] = item
        piece.marks[first:first + item.was] = bytes([ITEM]) + bytes([ITEM_REST]) * (item.was - 1)

    def link(self, at, to, name, was=2):
        self.report(at, self.link_item(to, name, was))

    def any_link(self, at, to, name=None, was=3):
        self.report(at, self.far_item('any', 3, to, name, was))

    def wide_link(self, at, to, name=None, was=3):
        self.report(at, self.far_item('wide', 4, to, name, was))

    def routine(self, at, to, was=2):
        self.report(at, Item(was, 2, 'routine', to))

    def tile_place(self, at, tiles, tile, was=2):
        self.report(at, self.made_item(self.converter.tile_place(tiles, tile), was))

    def map_place(self, at, tile_map, x, y, width, was=2):
        self.report(at, self.made_item(self.converter.map_place(tile_map, x, y, width), was))

    def put(self, at, data, was):
        self.report(at, self.made_item(data, was))

    def drop(self, at, count):
        if count:
            self.report(at, Item(count, 0, 'made', b''))

    # -- what is made --
    def add_item(self, item):
        piece = Piece(None, None, bytes(1), True, False)
        piece.marks[0] = ITEM
        piece.items[0] = item
        self.put_piece(piece)

    def add_link(self, to, name):
        self.add_item(self.link_item(to, name, 1))

    def add_any_link(self, to, name=None):
        self.add_item(self.far_item('any', 3, to, name, 1))

    def add_wide_link(self, to, name=None):
        self.add_item(self.far_item('wide', 4, to, name, 1))

    def add_routine(self, to):
        self.add_item(Item(1, 2, 'routine', to))

    def add_tile_place(self, tiles, tile):
        self.add_item(self.made_item(self.converter.tile_place(tiles, tile), 1))

    def add_map_place(self, tile_map, x, y, width):
        self.add_item(self.made_item(self.converter.map_place(tile_map, x, y, width), 1))

    # -- the forms --
    @staticmethod
    def made_item(data, was):
        data = bytes(data)
        return Item(was, len(data), 'made', data)

    def link_item(self, to, name, was):
        self.converter.seek(self, to, name)
        return Item(was, 2, 'link', to, name)

    def far_item(self, kind, size, to, name, was):
        self.converter.seek(self, to, name)
        return Item(was, size, kind, to, name)

    # -- the end --
    def lay_out(self):
        place = 0
        for piece in self.pieces:
            self.places.append(place)
            place = piece.lay_out(place)
        self.size = place

    def contents(self):
        made = bytearray()
        for piece in self.pieces:
            for first, (kind, _, count) in zip(piece.starts, piece.runs):
                if kind == PLAIN:
                    made += piece.data[first:first + count]
                elif kind == ITEM:
                    try:
                        made += self.converter.item_bytes(piece.items[first])
                    except ValueError as error:
                        where = '' if piece.at is None else ' at %06X' % (piece.at + first)
                        raise Stop('%s: %s%s: %s' % (self.walker, self.name, where, error)) from None
        return bytes(made)


class Set(Part):
    def __init__(self, converter, name, walker, follow):
        super().__init__(converter, name, walker)
        self.follow, self.followed, self.numbers = follow, set(), []

    def stretch(self, first, end, source=None):
        cartridge = source is None
        source = source or self.converter.rom
        if end <= first:
            raise ValueError('%s: the stretch from %06X to %06X' % (self.name, first, end))
        self.put_piece(Piece(source, first, source.bytes(first, end - first), self.follow is None, cartridge))

    def add(self, data, at=None):
        data = bytes(data)
        rom = self.converter.rom
        source = None if at is None else Source(data, at, rom.jp, rom)
        self.put_piece(Piece(source, at, data, self.follow is None or at is None, False))

    def item(self, number):
        self.numbers.append((number, len(self.pieces)))

    def start(self, at):
        self.converter.seek(self, at, self.name)

    def follow_from(self, at):
        piece = self.find(at)
        if piece is None:
            raise ValueError('this is not in the set')
        if self.follow and at not in self.followed:
            self.followed.add(at)
            self.follow(piece.source, self, at)

    def check_numbers(self):
        """Entry n of a set that is read by number begins at n times the size of an entry."""
        steps = set()
        for number, piece in self.numbers:
            place = self.places[piece] if piece < len(self.places) else self.size
            if number == 0 and place == 0:
                continue
            if number == 0 or place == 0 or place % number:
                raise Stop('%s: entry %d of %s begins at byte %X' % (self.walker, number, self.name, place))
            steps.add(place // number)
        if len(steps) > 1:
            raise Stop('%s: the entries of %s are not all of one size' % (self.walker, self.name))


class Table(Part):
    SIZES = {'u8': 1, 's8': 1, 'u16': 2, 's16': 2, 'u24': 3}

    def __init__(self, converter, row):
        super().__init__(converter, row['name'], 'tables.csv')
        self.type, self.count, self.entry = row['type'], int(row['count']), None
        self.source, self.first = converter.rom, None
        place = row['jp' if converter.rom.jp else 'us']
        if self.type == 'made':
            if place:
                raise ValueError('it is made and has an address')
            return
        if self.type not in self.SIZES or self.count < 1:
            raise ValueError('%s,%d is no form of a table' % (self.type, self.count))
        if not re.fullmatch(r'[0-9A-F]{6}(\+[0-9A-F]+)?', place):
            raise ValueError('"%s" is no address' % place)
        block, _, offset = place.partition('+')
        self.first = int(offset or block, 16)
        if offset:
            self.source = self.source.block(int(block, 16), 0)
        size = self.count * self.SIZES[self.type]
        self.put_piece(Piece(self.source, self.first, self.source.bytes(self.first, size), True, not offset))

    def at(self, i):
        if self.first is None:
            raise ValueError('%s is made and has no addresses' % self.name)
        return self.first + i * self.SIZES[self.type]

    @property
    def end(self):
        return self.at(self.count)

    def add(self, data):
        self.must_be_made()
        self.put_piece(Piece(None, None, bytes(data), True, False))

    def add_item(self, item):
        self.must_be_made()
        super().add_item(item)

    def must_be_made(self):
        if self.type != 'made':
            raise ValueError('%s lies in the cartridge, and nothing can be added to it' % self.name)

    def bytes(self, at, count):
        return self.source.bytes(at, count)

    def u8(self, at):
        return self.source.u8(at)

    def s8(self, at):
        return self.source.s8(at)

    def u16(self, at):
        return self.source.u16(at)

    def s16(self, at):
        return self.source.s16(at)

    def u24(self, at):
        return self.source.u24(at)


class Out:
    """What a walker declares its sets and tables with."""

    def __init__(self, converter, walker):
        self.converter, self.walker = converter, walker

    def set(self, name, follow=None):
        self.converter.check_set(name)
        if name in self.converter.sets:
            raise ValueError('the set %s was already made by %s' % (name, self.converter.sets[name].walker))
        made = self.converter.sets[name] = Set(self.converter, name, self.walker, follow)
        return made

    def table(self, name, entry=None):
        table = self.converter.tables.get(name)
        if table is None:
            raise ValueError('tables.csv has no table %s' % name)
        if name in self.converter.walked:
            raise ValueError('the table %s was already taken by %s' % (name, table.walker))
        self.converter.walked.add(name)
        table.walker, table.entry = self.walker, entry
        return table


# ---- the descriptions in src and tools ----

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
    if len(set(names)) != len(names) or len(names) >= NO_SET:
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


# ---- the conversion ----

class Converter:
    NATIVE_SIZES = {'u8': 1, 's8': 1, 'u16le': 2, 's16le': 2, 'u24le': 3, 'u32le': 4, 's32le': 4,
                    'DataLink': 3, 'DataWideLink': 4, 'ScreenPlace': 4}
    NEED_A_WALKER = ('DataLink', 'DataWideLink', 'ScreenPlace')

    def __init__(self, rom):
        self.rom = rom
        self.version = 'jp' if rom.jp else 'us'
        self.fields = read_fields(rom.jp)
        self.set_names = read_sets(rom.jp)
        self.tile_sets, self.tile_maps = read_enum('TileSet'), read_enum('TileMap')
        self.routine_names = read_routine_names(rom.jp)
        self.routine_numbers = {name: i + 1 for i, name in enumerate(self.routine_names)}
        self.sets, self.tables, self.walked, self.link_rows = {}, {}, set(), {}
        self.sought = []                        # (who, address, set or None): places that something leads to
        self.read_routines()

    def read_routines(self):
        """Every routine of the reference: by its address its name, and the bytes it takes. Two addresses can have one name:
        the native game has one function for both."""
        self.routines, self.program = {}, []
        for row in read_rows('routines.csv'):
            if not row[self.version]:
                continue
            at, size = int(row[self.version], 16), int(row[self.version + '_bytes'] or 0)
            known = (row['name'], bool(row['empty']))
            if self.routines.setdefault(at, known) != known:
                raise Stop('routines.csv: two routines at %06X' % at)
            if size:
                self.program.append((at, at + size, row['name']))
        self.program.sort()

    # -- asked by the parts --
    def check_set(self, name):
        if name not in self.set_names:
            raise ValueError('sets.inc has no set %s' % name)

    def seek(self, who, to, name):
        if name is not None:
            self.check_set(name)
        if to is not None:
            self.sought.append((who, to, name))

    def tile_place(self, tiles, tile):
        return self.screen_place(0, self.tile_sets, tiles, tile)

    def map_place(self, tile_map, x, y, width):
        if not 0 <= x < width or y < 0:
            raise ValueError('column %d, row %d of a map of %d columns' % (x, y, width))
        return self.screen_place(1, self.tile_maps, tile_map, y * width + x)

    @staticmethod
    def screen_place(is_map, names, name, place):
        if name not in names or not 0 <= place < SIXTEEN_BITS:
            raise ValueError('%s has no place %d' % (name, place))
        return struct.pack('<BBH', is_map, names.index(name), place)

    def find_set(self, to, name):
        """The set a link leads into; the only one that has the place when the link does not say."""
        if name is not None:
            return self.sets[name]
        found = [part for part in self.sets.values() if part.known(to)]
        if len(found) != 1:
            raise ValueError('%06X is in %s' % (to, ' and in '.join(part.name for part in found) or 'no set'))
        return found[0]

    def item_bytes(self, item):
        if item.kind == 'made':
            return item.values[0]
        if item.kind == 'routine':
            return struct.pack('<H', self.routine_number(item.values[0]))
        to, name = item.values
        if to is None:
            return {'link': struct.pack('<H', NO_LINK), 'any': struct.pack('<HB', NO_LINK, NO_SET),
                    'wide': struct.pack('<I', NO_SET << 24 | NO_WIDE_OFFSET)}[item.kind]
        part = self.find_set(to, name)
        place, number = part.native_place(to), self.set_names.index(part.name)
        if item.kind == 'wide':
            return struct.pack('<I', number << 24 | place)
        if part.size > SIXTEEN_BITS or place >= NO_LINK:
            raise ValueError('%s has %X bytes, too many for a link of 16 bits' % (part.name, part.size))
        return struct.pack('<H', place) if item.kind == 'link' else struct.pack('<HB', place, number)

    def routine_number(self, to):
        if to is None:
            return 0
        if to not in self.routines:
            raise ValueError('routines.csv has no routine at %06X' % to)
        name, empty = self.routines[to]
        if empty:
            return 0
        if name not in self.routine_numbers:
            raise ValueError('%s, the routine at %06X, is in no src/actor/routines_*.inc' % (name, to))
        return self.routine_numbers[name]

    # -- the steps --
    def run(self):
        self.begin_tables()
        self.run_walkers()
        self.begin_link_tables()
        for name in self.set_names:
            if name not in self.sets:
                raise Stop('no walker makes the set %s' % name)
        self.follow_all()
        parts = [self.tables[name] for name in self.fields] + [self.sets[name] for name in self.set_names]
        for part in parts:
            part.lay_out()
        for part in self.sets.values():
            part.check_numbers()
        self.check_tables()
        self.check_program(parts)
        self.check_shared()
        self.list_unread()
        return self.join([part.contents() for part in parts])

    def begin_tables(self):
        for row in read_rows('tables.csv'):
            if row['name'] in self.tables:
                raise Stop('tables.csv: %s is there twice' % row['name'])
            try:
                self.tables[row['name']] = Table(self, row)
            except ValueError as error:
                raise Stop('tables.csv: %s: %s' % (row['name'], error)) from None

        last = None
        for row in read_rows('links.csv'):
            if row['table'] != last and row['table'] in self.link_rows:
                raise Stop('links.csv: the rows of %s do not stand together' % row['table'])
            last = row['table']
            self.link_rows.setdefault(last, []).append(row)

        both = self.tables.keys() & self.link_rows.keys()
        named = self.tables.keys() | self.link_rows.keys()
        for names, message in ((both, 'in tables.csv and in links.csv'), (named - self.fields.keys(), 'not in tables.h'),
                               (self.fields.keys() - named, 'neither in tables.csv nor in links.csv')):
            if names:
                raise Stop('tables that are %s: %s' % (message, ', '.join(sorted(names))))

    def run_walkers(self):
        folder = os.path.join(TOOLS, 'formats')
        for file in sorted(os.listdir(folder)):
            if not file.endswith('.py'):
                continue
            spec = importlib.util.spec_from_file_location('formats_' + file[:-3], os.path.join(folder, file))
            module = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(module)
            try:
                module.walk(self.rom, Out(self, file))
            except ValueError as error:
                raise Stop('%s: %s' % (file, error)) from None

    def begin_link_tables(self):
        for name, rows in self.link_rows.items():
            if [int(row['index']) for row in rows] != list(range(len(rows))) or len({row['set'] for row in rows}) != 1:
                raise Stop('links.csv: %s: the numbers do not go up from 0, or the rows have several sets' % name)
            table = self.tables[name] = Table(self, {'name': name, 'type': 'made', 'count': len(rows), 'us': '', 'jp': ''})
            table.walker, table.entry = 'links.csv', 2
            self.walked.add(name)
            for row in rows:
                place = row[self.version]
                if place != '-' and not re.fullmatch(r'[0-9A-F]{6}', place):
                    raise Stop('links.csv: %s: "%s" is no address' % (row['entry'], place))
                try:
                    table.add_link(None if place == '-' else int(place, 16), row['set'])
                except ValueError as error:
                    raise Stop('links.csv: %s: %s' % (row['entry'], error)) from None

    def follow_all(self):
        """Reads from every place something leads to, until there are no new ones."""
        while self.sought:
            who, to, name = self.sought.pop()
            owner = who
            try:
                part = self.find_set(to, name)
                if part.known(to):
                    owner = part
                part.follow_from(to)
            except ValueError as error:
                raise Stop('%s: %06X, where %s leads: %s' % (owner.walker, to, who.name, error)) from None

    def check_tables(self):
        for name, (native, together) in self.fields.items():
            table = self.tables[name]
            if name not in self.walked and (table.type == 'made' or native in self.NEED_A_WALKER):
                raise Stop('no walker makes the table %s' % name)
            if table.type == 'made' and table.entry and table.size != table.entry * table.count:
                raise Stop('%s: %s has %d bytes, not %d entries of %d'
                           % (table.walker, name, table.size, table.count, table.entry))
            sizes = [table.entry, self.NATIVE_SIZES.get(native, 1) * together, table.count if table.type == 'made' else None]
            for size in filter(None, sizes):
                if table.size == 0 or table.size % size:
                    raise Stop('%s: %s has %d bytes, no whole number of %d' % (table.walker, name, table.size, size))

    def check_program(self, parts):
        """No byte of the original program goes into the file."""
        starts = [first for first, _, _ in self.program]
        longest = max((end - first for first, end, _ in self.program), default=0)
        for part in parts:
            for piece in part.pieces:
                if not piece.cartridge:
                    continue
                for first, end in piece.kept():
                    number = bisect.bisect_left(starts, first - longest)
                    while number < len(starts) and starts[number] < end:
                        begin, over, name = self.program[number]
                        if over > first:
                            raise Stop('%s: %s has bytes of the routine %s at %06X' % (part.walker, part.name, name, begin))
                        number += 1

    def check_shared(self):
        kept = sorted((first, end, part.name) for part in self.sets.values() for piece in part.pieces if piece.cartridge
                      for first, end in piece.kept())
        for (_, end, name), (second, _, other) in zip(kept, kept[1:]):
            if second < end:
                raise Stop('the sets %s and %s share the bytes at %06X' % (name, other, second))

    def list_unread(self):
        for part in self.sets.values():
            for piece in part.pieces:
                for first, (kind, _, count) in zip(piece.starts, piece.runs):
                    if kind == UNREAD:
                        print('%s: %s: %d bytes at %06X are not read' % (part.walker, part.name, count, piece.at + first))

    def join(self, contents):
        head = struct.Struct('<8s6I')
        size = head.size + 8 * len(contents) + 4 * len(self.routine_names)
        directory, names, name_places = b'', b'', b''
        for name in self.routine_names:
            name_places += struct.pack('<I', size + len(names))
            names += name.encode('ascii') + b'\0'
        size += len(names)
        for data in contents:
            directory += struct.pack('<II', size, len(data))
            size += len(data)
        return b''.join([head.pack(MAGIC, FORMAT, self.rom.jp, size, len(self.fields), len(self.set_names),
                                   len(self.routine_names)), directory, name_places, names] + contents)


def read_rom(version, path):
    name, digest = ROMS[version]
    path = path or os.path.join(PORT, '..', '..', 'references', name)
    try:
        with open(path, 'rb') as file:
            data = file.read()
    except OSError as error:
        raise Stop('the ROM cannot be read: %s' % error) from None
    if hashlib.sha1(data).hexdigest() != digest:
        raise Stop('%s is not the ROM of %s that this converter knows' % (path, os.path.splitext(name)[0]))
    return Rom(data, version == 'jp')


def main(arguments):
    if not 1 <= len(arguments) <= 2 or arguments[0] not in ROMS:
        raise Stop(__doc__.strip())
    sys.dont_write_bytecode = True
    made = Converter(read_rom(arguments[0], arguments[1] if len(arguments) == 2 else None)).run()
    os.makedirs(os.path.dirname(OUTPUT), exist_ok=True)
    with open(OUTPUT + '.new', 'wb') as file:
        file.write(made)
    os.replace(OUTPUT + '.new', OUTPUT)
    print('%s: %d bytes' % (os.path.relpath(OUTPUT), len(made)))


if __name__ == '__main__':
    try:
        main(sys.argv[1:])
    except Stop as stop:
        sys.exit(str(stop))
