"""What the big enemies look like: their animations, pictures and tiles, and what the shared store of tiles begins with."""

import struct

ANIMATION_BANK = 0xC10000       # the animations and the squares of the pictures that are pieces of map
FIRST_PICTURE_BANK = 0xCA       # an animation's pictures are read from here until a command names another bank
SLOTS = 77                      # of the shared store
EFFECT_PIECE_PLACES = 0xD0BB0C  # the address of each piece of the effects' pictures, in bank DB
EFFECT_PIECES, EFFECT_PIECE_BYTES = 12, 0x400
TILE_BYTES, GROUND_TILE_BYTES = 32, 64
SHEET_TILES = 512

# How many bytes belong to each command of an animation (src/actor/animation_commands.h).
OPERANDS = {0x01: 0, 0x03: 0, 0x05: 0, 0x07: 0, 0x09: 0, 0x0B: 0, 0x0D: 2, 0x0F: 0, 0x11: 2, 0x13: 4, 0x15: 2, 0x17: 2, 0x19: 1,
            0x1B: 0, 0x1D: 1, 0x1F: 2, 0x21: 2, 0x23: 3, 0x25: 4, 0x27: 0, 0x29: 0, 0x2B: 0, 0x2D: 2, 0x2F: 2, 0x31: 2, 0x33: 6}
GO_TO, SET_NUMBER, CHANGE, PICTURE_BANK, REPEAT = 0x11, 0x13, 0x15, 0x19, 0x1B
REPEATED = -1                   # an animation that goes over to itself

# The animations of actors that are drawn on the turning layer: their pieces of map have a byte a square, all others two.
TURNING = frozenset((*range(0x10F, 0x118), 0x17B))

# Secret of Mana's animation 0x119 names its picture without the bank. Nothing plays it. What stands there in bank C7 is no
# picture; in Seiken Densetsu 2 it has the empty one.
PICTURE_WITHOUT_BANK, EMPTY_PICTURE = 0xC7BE58, 0xCABE58

# The entries of actor_tile_loads that are packed a second time, in the game's common way: those for the setup scripts' commands
# 29 and 30, and two that no script uses, 0x0B and 0x2C.
TWICE_PACKED = frozenset((0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x09, 0x0A, 0x0B, 0x12, 0x14, 0x17, 0x1A, 0x1C, 0x1D,
                          0x24, 0x26, 0x2C))


def walk(rom, out):
    animations = out.set('ACTOR_ANIMATIONS', follow=read_already)
    animations.stretch(rom.ver(0xC1664E, 0xC168CE), rom.ver(0xC17DEB, 0xC17FB0))
    pictures = out.set('ACTOR_PICTURES', follow=picture)
    for first, end in rom.ver(((0xCABE58, 0xCAFF68), (0xC7C500, 0xC7FA22), (0xDBFCA0, 0xDBFF8A)),
                              ((0xCA8058, 0xCAFEA4), (0xDBFCA0, 0xDBFF8A))):
        pictures.stretch(first, end)

    scripts = out.table('animation_scripts')
    copied = into_the_next(rom, all_animations(rom, Unread(), Unread(scripts), {}))
    for at, place in copied.items():
        pictures.add(rom.bytes(at, picture_end(rom, at) - at), at=place)
    squares = {}                        # address of a piece of map -> width, height, and whether for the turning layer
    for at, turning in all_animations(rom, animations, scripts, copied).items():
        find_squares(rom, at, turning, squares)
    layers = out.set('ACTOR_MAP_SQUARES')
    for at, (width, height, turning) in sorted(squares.items()):
        layers.add(unpack_squares(rom, at, width * height * (1 if turning else 2)), at=squares_place(at))

    starts = out.set('TILE_SLOT_STARTS')
    starts.stretch(rom.ver(0xC1651A, 0xC1679A), rom.ver(0xC1651A, 0xC1679A) + 4 * SLOTS)
    tile_loads(rom, out)
    pieces = out.set('EFFECT_PIECES')
    for i in range(EFFECT_PIECES):
        pieces.item(i)
        pieces.add(unpack_planes(rom.bytes, 0xDB0000 | rom.u16(EFFECT_PIECE_PLACES + 2 * i), EFFECT_PIECE_BYTES))


# ---- animations ----

def read_already(rom, s, at):
    """Where an animation's pictures lie depends on the bank named before them, so all_animations has read them all."""


class Unread:
    """In place of a set or table: takes what is reported and keeps nothing, for a first reading."""

    def __init__(self, table=None):
        self.table = table

    def __getattr__(self, name):
        if name in ('at', 'count'):
            return getattr(self.table, name)
        return lambda *arguments, **named: None


def all_animations(rom, s, table, copied):
    """Reads all animations; the addresses of their pictures, and whether these are for the turning layer."""
    starts = [rom.u16(table.at(i)) for i in range(table.count)]
    for i, start in enumerate(starts):
        table.link(table.at(i), past_bank(rom, ANIMATION_BANK | start) if start else None, 'ACTOR_ANIMATIONS')
    pictures = {}
    seen = set()
    to_read = [(i, FIRST_PICTURE_BANK) for i, start in enumerate(starts) if start]
    while to_read:
        number, bank = to_read.pop()
        if (number, bank) in seen:
            continue
        seen.add((number, bank))
        start = ANIMATION_BANK | starts[number]
        for at, other, next_bank in animation(rom, s, start, bank, copied):
            if at is not None:
                turning = number in TURNING
                if pictures.setdefault(at, turning) != turning:
                    raise ValueError(f'{at:06X}: a picture for the turning layer and for another')
                continue
            if other == REPEATED:
                other = number
            if other >= len(starts) or not starts[other]:
                raise ValueError(f'{start:06X}: goes over to animation {other:X}, which there is not')
            to_read.append((other, next_bank))
    return pictures


def animation(rom, s, start, bank, copied):
    """Reads one animation. Yields the address of each picture, or the number of the animation it goes over to; with the bank."""
    at = start
    seen = set()
    while (at, bank) not in seen:
        seen.add((at, bank))
        command = rom.u8(at)
        if not command & 1:
            to = bank << 16 | rom.u16(at)
            if to == PICTURE_WITHOUT_BANK and not rom.jp:
                to = EMPTY_PICTURE
            s.link(at, copied.get(to, to), 'ACTOR_PICTURES')
            s.plain(at + 2, 1)
            yield to, None, bank
            if rom.u8(at + 2) == 0:
                return
            at += 3
            continue
        if command not in OPERANDS:
            raise ValueError(f'{at:06X}: an animation has a command {command:02X}')
        if command == SET_NUMBER:
            raise ValueError(f'{at:06X}: an animation sets a field of its actor, which none did; its number has to be made here')
        if command == PICTURE_BANK:
            bank = rom.u8(at + 1)
            s.drop(at, 2)
            at += 2
            continue
        s.plain(at, 1)
        if command == GO_TO:
            to = start + rom.u16(at + 1)
            s.link(at + 1, past_bank(rom, to), 'ACTOR_ANIMATIONS')
            at = to
            continue
        s.plain(at + 1, OPERANDS[command])
        if command == CHANGE:
            yield None, rom.u16(at + 1), bank
            return
        if command == REPEAT:
            yield None, REPEATED, bank
            return
        at += 1 + OPERANDS[command]


def past_bank(rom, at):
    """The commands that name a bank are left out, so a link to one goes to what follows."""
    while rom.u8(at) == PICTURE_BANK:
        at += 2
    return at


# ---- pictures ----

COPY = 0x4000000                # the addresses of the copies: this and 256 for each byte of the original


def into_the_next(rom, pictures):
    """Pictures of pieces of map that have no boxes. The original reads them all the same, out of the pictures that follow, and even out
    of the addresses there. Such a picture gets a copy of its own with these bytes. Address -> the place of the copy."""
    addresses = set()                   # the bytes that hold addresses of squares
    for at in pictures:
        if rom.u16(at) & 0x8000:
            for piece in range(rom.u8(at)):
                addresses.update((at + 10 + 6 * piece, at + 11 + 6 * piece))
    return {at: COPY + (at << 8) for at in pictures
            if rom.u16(at) & 0x8000 and any(byte in addresses for byte in range(at + 6 + 6 * rom.u8(at), picture_end(rom, at)))}


def picture_end(rom, at):
    head = rom.u16(at)
    count = head & 0xFF
    at += 6 + 6 * count if head & 0x8000 else 2 + 4 * count if count else 0
    for _ in range(3):
        at += 4 if rom.u16(at) else 2
    return at


def picture(rom, s, at):
    """Its head, its sprites or pieces of map, and three boxes, which have a place only when they have a size. When it has no
    sprites the boxes begin with its head."""
    head = rom.u16(at)
    count = head & 0xFF
    end = picture_end(rom, at)
    if head & 0x8000:
        s.plain(at, 6)
        at += 6
        for _ in range(count):
            s.plain(at, 4)
            s.link(at + 4, squares_place(ANIMATION_BANK | rom.u16(at + 4)), 'ACTOR_MAP_SQUARES')
            at += 6
    s.plain(at, end - at)


def find_squares(rom, at, turning, squares):
    head = rom.u16(at)
    if not head & 0x8000:
        return
    for piece in range(at + 6, at + 6 + 6 * (head & 0xFF), 6):
        form = (rom.u8(piece + 2), rom.u8(piece + 3), turning)
        if squares.setdefault(ANIMATION_BANK | rom.u16(piece + 4), form) != form:
            raise ValueError(f'{piece:06X}: a piece of map in two sizes')


def squares_place(at):
    """Unpacked they take more room than there is between them in the cartridge, so each gets addresses of its own."""
    return 0x200000000 + ((at & 0xFFFF) << 16)


def unpack_squares(rom, at, count):
    kind = rom.u8(at)
    if kind == 0:
        return rom.bytes(at + 1, count)
    if kind != 1:
        raise ValueError(f'{at:06X}: a piece of map packed in the unknown way {kind:02X}')
    return unpack_planes(rom.bytes, at + 1, count)


# ---- tiles ----

def unpack_planes(read, at, count, end=None):
    """The packing of the big enemies: a control byte before every eight, its highest bit first; 1 is the next byte, 0 the byte
    two before, which is the row above of the same plane. With `end` it stops there even when `count` is not reached."""
    made = bytearray(2)
    while len(made) < count + 2 and at != end:
        control = read(at, 1)[0]
        at += 1
        for bit in range(8):
            if len(made) == count + 2:
                break
            if control & 0x80 >> bit:
                made += read(at, 1)
                at += 1
            else:
                made.append(made[-2])
    return bytes(made[2:])


def tile_loads(rom, out):
    """An entry of the original: the bank of the packed tiles, the bank they go to (0: the screen's memory), their address, the
    one they go to, their size."""
    table = out.table('actor_tile_loads', entry=9)
    tiles = out.set('ACTOR_TILES')
    entries = []                        # for each: its address, (address of the tiles, whether packed twice), its size
    longest = {}                        # the second of these -> the tiles, as many as any entry takes
    for number in range(table.count // 8):
        at = table.at(8 * number)
        source = (table.u8(at) << 16 | table.u16(at + 2), number in TWICE_PACKED)
        made = load(rom, *source, table.u16(at + 6))
        entries.append((at, source, len(made)))
        if len(made) > len(longest.get(source, b'')):
            longest[source] = made
    first = {}                          # the same -> its first piece of 32 bytes
    pieces = 0
    for source, made in longest.items():
        if len(made) % TILE_BYTES:
            raise ValueError(f'{source[0]:06X}: not whole tiles')
        first[source] = pieces
        pieces += len(made) // TILE_BYTES
        tiles.add(made)
    for at, source, size in entries:
        to_sheet, tile_set, tile, tile_bytes = tile_target(at, table.u8(at + 1), table.u16(at + 4))
        if size % tile_bytes or to_sheet and tile + size // tile_bytes > SHEET_TILES:
            raise ValueError(f'{at:06X}: {size} bytes of tiles do not fit')
        table.put(at, bytes((to_sheet,)), was=1)
        table.tile_place(at + 1, tile_set, tile, was=2)
        table.put(at + 3, struct.pack('<H', first[source]), was=2)
        table.put(at + 5, struct.pack('<H', size // tile_bytes), was=3)


def load(rom, at, twice, size):
    """The tiles of an entry. Two that are packed twice end before the size they are said to have: the original goes on with what
    happens to lie in its work RAM."""
    if not twice:
        return unpack_planes(rom.bytes, at, size)
    packed = rom.unpack(at)

    def read(place, count):
        if place + count > len(packed):
            raise ValueError(f'{at:06X}: the tiles end in the middle of eight bytes')
        return packed[place:place + count]

    return unpack_planes(read, 0, size, end=len(packed))


def tile_target(at, bank, to):
    """Whether they go to the sheet; the tile set, which for the sheet means nothing; the tile; the bytes of one."""
    if bank == 0x7F:
        if to == 0x4000:                # the flyer's, from where the original sends them to the turning layer in parts
            return 0, 'TILES_GROUND', 0, GROUND_TILE_BYTES
        if 0x2000 <= to < 0x4000:
            to_sheet, tile_set, place = 1, 'TILES_SPRITES', to - 0x2000
        elif 0x6000 <= to < 0x8000:     # the store's second half
            to_sheet, tile_set, place = 1, 'TILES_SPRITES', to - 0x4000
        else:
            raise ValueError(f'{at:06X}: tiles for {to:04X} in work RAM')
    elif bank == 0:
        if to == 0:                     # the high bytes of the words there: the dots of the turning layer
            return 0, 'TILES_GROUND', 0, GROUND_TILE_BYTES
        if 0x2000 <= to < 0x3800:
            to_sheet, tile_set, place = 0, 'TILES_MAP', to * 2
        elif 0x6000 <= to < 0x8000:
            to_sheet, tile_set, place = 0, 'TILES_SPRITES', (to - 0x6000) * 2
        else:
            raise ValueError(f'{at:06X}: tiles for {to:04X} in video memory')
    else:
        raise ValueError(f'{at:06X}: tiles for bank {bank:02X}')
    if place % TILE_BYTES:
        raise ValueError(f'{at:06X}: tiles that do not begin at a tile')
    return to_sheet, tile_set, place // TILE_BYTES, TILE_BYTES
