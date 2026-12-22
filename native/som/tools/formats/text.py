"""The texts of the menus, the names, the font, the windows' tables and the lists the menu screens are drawn from."""

import struct

# ---- the texts ----

# The codes that stand in these texts. Below FIRST_LETTERS a byte is a code; 0 ends the text, LINE_END is a letter's place.
END, PERSON_NAME, COLUMN, FIRST_LETTERS, LINE_END, LAST_RUN = 0x00, 0x57, 0x5C, 0x5F, 0x7F, 0x7E
FIRST_LATER_PAGE = 0x68         # Japanese: from here on up to four letters of the pages 2 to 7, before it up to eight of page 1

MENU_TEXTS = (
    ((0xC033F0, 0xC036A2), (0xC77313, 0xC774EB), (0xC7784C, 0xC77BB7)),
    ((0xC7732E, 0xC77357), (0xC77358, 0xC77431), (0xC7778B, 0xC777F8), (0xC7783A, 0xC77BFA)),
)
NAMES = (0xCA98E1, 0xCAB3AC), (0xCA57AC, 0xCA6EC1)
NAME_TABLES = ('spell_names', 'thing_names', 'enemy_names', 'weapon_description_pointers', 'spell_description_pointers')
MENU_BANK = 0xC70000            # of all the menus' texts and lists that a table names

# ---- the font ----

FONT = (0xD2DC00, 0xD2DFE4), (0xD2DC00, 0xD30000)       # 83 letters of 12 bytes; 512 letters of 18 bytes

# ---- the tables of one version ----

LETTER_PAIRS = 0xC77299         # American
LETTERS = range(0x80, 0xD3)
KANA_COLUMN_TILES = 0xC01F0B    # Japanese
NOT_THERE = 0xFF                # fills such a table for the version whose program does not have it

# ---- the lists of the menu screens ----

LAYOUTS = (0xC774EC, 0xC777E5), (0xC77431, 0xC77724)
NO_LABELS = 0xC774EA, 0xC77356  # two bytes of 0; the first of them is an empty text as well
SCREEN = 6                      # bytes: texts, windows, labels
WINDOW, TINTED, BOARD = 1, 2, 9
KIND = 0x1F
MAP_CELLS = 32 * 32
PIECES = (
    (0xC777C7, 0xC77706), (0xC77703, 0xC77642), (0xC77765, 0xC776A4), (0xC776AF, 0xC775EE),
    (0xC776E3, 0xC77622), (0xC776D1, 0xC77610), (0xC776F5, 0xC77634), (0xC777D1, 0xC77710),
)

# ---- places and sizes ----

SPRITE_TILES = 0x6000           # where the sprites' tiles begin in video memory, in words
TILE_WORDS, TILE_BYTES = 16, 32
MAP_ROW_BYTES = 64


def walk(rom, out):
    texts = out.set('MENU_TEXTS', follow=text)
    for stretch in rom.ver(*MENU_TEXTS):
        texts.stretch(*stretch)
    names = out.set('NAMES', follow=text)
    names.stretch(*rom.ver(*NAMES))
    for name in NAME_TABLES:
        links(rom, out.table(name), 'NAMES', None)
    links(rom, out.table('weapon_kind_names'), 'MENU_TEXTS', MENU_BANK)
    links(rom, out.table('ailment_name_pointers'), 'MENU_TEXTS', MENU_BANK)

    out.set('FONT').stretch(*rom.ver(*FONT))
    letter_pairs(rom, out.table('letter_pairs', entry=2))
    kana_columns(rom, out.table('kana_column_tiles', entry=1))

    layouts = out.set('MENU_LAYOUTS')
    layouts.add(rom.bytes(rom.ver(*NO_LABELS), 2), at=rom.ver(*NO_LABELS))
    layouts.stretch(*rom.ver(*LAYOUTS))
    for piece in PIECES:
        picture(rom, layouts, rom.ver(*piece))
    screens(rom, out.table('menu_screens', entry=SCREEN), layouts)

    for name in ('flight_strip_places', 'flight_clear_places', 'text_sprite_places'):
        sprite_places(out.table(name))
    in_units(out.table('text_sprite_tiles', entry=1), TILE_BYTES)
    in_units(out.table('window_map_rows', entry=1), MAP_ROW_BYTES)


def links(rom, table, name, bank):
    """A table of links to texts; `bank` where the program gives it and it is not the table's own."""
    for i in range(table.count):
        at = table.at(i)
        table.link(at, rom.near(at if bank is None else bank, table.u16(at)), name)


def text(rom, s, at):
    """Reads one text from `at` to its end."""
    while True:
        code = rom.u8(at)
        length = 1
        if code in (PERSON_NAME, COLUMN):
            length = 2
        elif code != END and code < FIRST_LETTERS:
            raise ValueError('%06X: the code %02X in a text of a menu' % (at, code))
        elif rom.jp and FIRST_LETTERS <= code <= LAST_RUN:
            length = 2 + (code & (7 if code < FIRST_LATER_PAGE else 3))
        s.plain(at, length)
        if code == END:
            return
        at += length


def letter_pairs(rom, table):
    """What the codes for two letters stand for: only the American texts have such."""
    if rom.jp:
        table.add(bytes([NOT_THERE]) * (table.count * 2))
        return
    pairs = rom.bytes(LETTER_PAIRS, table.count * 2)
    for i, letter in enumerate(pairs):
        if letter not in LETTERS:
            raise ValueError('%06X: %02X is no letter' % (LETTER_PAIRS + i, letter))
    table.add(pairs)


def kana_columns(rom, table):
    """Where the columns of letters begin on the screen: only the Japanese letters are not as wide as a tile."""
    if rom.jp:
        table.add(rom.bytes(KANA_COLUMN_TILES, table.count))
    else:
        table.add(bytes([NOT_THERE]) * table.count)


def screens(rom, table, layouts):
    """The records of the menu screens, and the lists they lead to."""
    for at in range(table.at(0), table.end, SCREEN):
        titles, windows, labels = (rom.near(MENU_BANK, table.u16(at + field)) for field in (0, 2, 4))
        table.link(at, titles, 'MENU_TEXTS')
        table.link(at + 2, windows, 'MENU_LAYOUTS')
        table.link(at + 4, labels, 'MENU_LAYOUTS')
        window_list(rom, layouts, windows)
        label_list(rom, layouts, labels)


def cell(rom, s, at):
    """A place in the map, of which the cartridge has the byte and the game the cell."""
    place = rom.u16(at)
    if place % 2 or place // 2 >= MAP_CELLS:
        raise ValueError('%06X: %04X is no place in the map of a menu' % (at, place))
    s.put(at, struct.pack('<H', place // 2), 2)


def window_list(rom, s, at):
    """Windows and pictures up to a 0: the entry's byte, its place, and what else its kind has."""
    while rom.u8(at) != 0:
        kind = rom.u8(at) & KIND
        if not WINDOW <= kind <= BOARD:
            raise ValueError('%06X: %02X is no kind of an entry' % (at, kind))
        cell(rom, s, at + 1)
        at += 3 + {WINDOW: 2, TINTED: 1}.get(kind, 0)


def label_list(rom, s, at):
    """Single letters up to a 0, a tile and a place each; then runs up to a 0, their length, the first tile and a place."""
    for before in (1, 2):
        while rom.u8(at) != 0:
            cell(rom, s, at + before)
            at += before + 2
        at += 1


def picture(rom, s, at):
    """Columns, rows, and a word for each tile."""
    s.plain(at, 2 + rom.u8(at) * rom.u8(at + 1) * 2)


def sprite_places(table):
    """Places in video memory where tiles of the sprites go."""
    for i in range(table.count):
        at = table.at(i)
        words = table.u16(at) - SPRITE_TILES
        if words < 0 or words % TILE_WORDS:
            raise ValueError('%06X: no tile of the sprites begins at %04X' % (at, table.u16(at)))
        table.tile_place(at, 'TILES_SPRITES', words // TILE_WORDS)


def in_units(table, unit):
    """Sizes that the cartridge has in bytes, and the game in `unit`s."""
    for i in range(table.count):
        at = table.at(i)
        size = table.u16(at)
        if size == 0 or size % unit or size // unit > 0xFF:
            raise ValueError('%06X: %04X is no number of pieces of %d bytes' % (at, size, unit))
        table.put(at, bytes([size // unit]), 2)
