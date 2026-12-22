"""The messages of a fight, the names of the places a game is saved at, and where the save screens' texts go."""

import struct

# From the first text to behind the last 0. The texts lie one behind the other; the two scripts for the window end them.
BATTLE_TEXTS = (0xC05E6B, 0xC06381), (0xC06031, 0xC063FE)

# The pieces the code names by itself, in the order of BattleText (menu/battle_messages.h). In the Japanese version a spell's
# level and "reaches level" begin with the same text.
PIECES = (
    (0xC06251, 0xC06308),       # LEVEL_OF_SPELL
    (0xC06256, 0xC06308),       # REACHES_LEVEL
    (0xC06263, 0xC0630D),       # LEVEL_END
    (0xC06265, 0xC06312),       # WEAPON_SKILL_UP
    (0xC06279, 0xC06320),       # MAGIC_SKILL_UP
    (0xC0628C, 0xC0632D),       # HP
    (0xC06290, 0xC06331),       # MP
    (0xC06294, 0xC06335),       # MONEY_INSIDE
    (0xC062A0, 0xC0633E),       # THING_FOUND
    (0xC062A3, 0xC06348),       # MAGIC_REPELLED
    (0xC062B7, 0xC06354),       # GETS_WHACKED
    (0xC062C6, 0xC0635E),       # THING_NO_ROOM
    (0xC062D2, 0xC06366),       # EXPERIENCE
    (0xC062D7, 0xC0636B),       # MONEY_TOTAL
    (0xC062E2, 0xC06374),       # RECOVERY_FAILED
    (0xC062F3, 0xC0637F),       # MAGIC_FADED
    (0xC06303, 0xC06389),       # STILL_ALIVE
    (0xC06310, 0xC06394),       # NO_WALL_UNDO
    (0xC0637D, 0xC063FA),       # WINDOW_OPEN
    (0xC0637F, 0xC063FC),       # WINDOW_CLOSE
)
TEXT_TABLES = ('ailment_texts', 'weak_element_texts', 'trap_texts', 'weapon_kind_texts', 'enemy_attack_texts',
               'strength_texts', 'random_effect_texts')

PLACE_NAMES = 0xCAB3AC, 0xCA6EC1

MENU_TILES = 0x6000             # where the menu's tiles begin in video memory, in words
TILE_WORDS, TILE_BYTES = 8, 16

# The big enemies' tiles: eight bytes an entry, bank of the packed tiles, bank they go to, their place there, where they go,
# how many bytes. Those of TWICE are packed twice: what the first unpacking gives lies at 7F6000 until it is sent.
TILE_LOADS = 0xD0BC52
TWICE = {0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 18, 20, 23, 26, 28, 29, 36, 38, 44}
TWICE_AT = 0x6000
SHEET_BANK = 0x7F
SHEET_GAP = 0x4000, 0x6000      # tiles that come to the first of these places go on at the second
FIELDS_AT = 0x6720              # two fields of the map's second layer: row 78, columns 32 and 33


def walk(rom, out):
    texts = out.set('BATTLE_TEXTS')
    texts.stretch(*rom.ver(*BATTLE_TEXTS))
    pieces = out.table('battle_texts')
    for place in PIECES:
        pieces.add_link(rom.ver(*place), 'BATTLE_TEXTS')
    for name in TEXT_TABLES:
        links(rom, out.table(name), 'BATTLE_TEXTS')

    place_names(rom, out)
    save_places(out)
    rests = out.table('tile_load_rests', entry=3)
    for number in range(rests.count):
        rests.add(tile_load_rest(rom, number))


def links(rom, table, name):
    for i in range(table.count):
        table.link(table.at(i), rom.near(table.at(i), rom.u16(table.at(i))), name)


def place_names(rom, out):
    """64 names, one behind the other, each with a 0 at its end."""
    table = out.table('place_name_pointers')
    first = rom.ver(*PLACE_NAMES)
    end = first
    for i in range(table.count):
        at = rom.near(table.at(i), rom.u16(table.at(i)))
        if at < first:
            raise ValueError('%06X: the name of a place before the first one' % table.at(i))
        while rom.u8(at) != 0:
            at += 1
        end = max(end, at + 1)
    out.set('PLACE_NAMES').stretch(first, end)
    links(rom, table, 'PLACE_NAMES')


def save_places(out):
    """Places in video memory become tiles of TILES_MENU, lengths in bytes become tiles."""
    for name in 'save_list_tiles', 'save_side_text_tiles':
        table = out.table(name)
        for i in range(table.count):
            put_whole(table, i, table.u16(table.at(i)) - MENU_TILES, TILE_WORDS)
    table = out.table('save_side_text_lengths')
    for i in range(table.count):
        put_whole(table, i, table.u16(table.at(i)), TILE_BYTES)


def put_whole(table, i, amount, tile):
    if amount < 0 or amount % tile:
        raise ValueError('%06X: no whole tile' % table.at(i))
    table.put(table.at(i), struct.pack('<H', amount // tile), 2)


def tile_load_rest(rom, number):
    """What unpacking the tiles of one entry leaves in the two fields: 1 and their two bytes, or three times 0."""
    entry = TILE_LOADS + 8 * number
    packed = rom.u8(entry) << 16 | rom.u16(entry + 2)
    if number in TWICE:
        data = rom.unpack(packed)
        at = FIELDS_AT - TWICE_AT
        rest = data[at:at + 2]
    elif rom.u8(entry + 1) == SHEET_BANK:
        rest = sheet_bytes(rom, packed, rom.u16(entry + 4), rom.u16(entry + 6))
    else:
        rest = b''
    if len(rest) == 1:
        raise ValueError('%06X: the tiles end between the two fields' % entry)
    return b'\x01' + rest if rest else bytes(3)


def sheet_bytes(rom, at, to, size):
    """The big enemies' packing: a control byte before every eight, highest bit first; 1 a new byte, 0 the one before the last."""
    found = bytearray()
    last = before = 0
    for _ in range((size + 7) // 8):
        control = rom.u8(at)
        at += 1
        for bit in range(7, -1, -1):
            if control >> bit & 1:
                byte = rom.u8(at)
                at += 1
            else:
                byte = before
            before, last = last, byte
            if to in (FIELDS_AT, FIELDS_AT + 1):
                found.append(byte)
            to += 1
        if to == SHEET_GAP[0]:
            to = SHEET_GAP[1]
    return bytes(found)
