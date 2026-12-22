"""The map of the world, and the pictures and colours of the flight over it. All of it lies at the same places in both versions."""

FIELDS = 512                    # the world is so many fields each way
KINDS = 0xC0                    # kinds of field; a byte from here on begins a run

ROW_STARTS, ROW_BANKS = 0xC68000, 0xC67FC0
GROUND, GROUND_ROWS, GROUND_TILES = 0xC60000, 0xC67D80, 256
PALETTES, PALETTES_OTHER, PALETTE_BYTES = 0xC67E00, 0xC64840, 15 * 15 * 2
HORIZON_TILES, HORIZON_NEAR, HORIZON_FAR = 0xC62000, 0xC65700, 0xC64A00
NEAR_COLUMNS, FAR_COLUMNS, COLUMN = 224, 160, 16
CREATURE = 0xC63000
TILES_BYTES = 0x1000            # 128 tiles of 16 colours
MARKS = 0xC2AECC

# The upper byte of the tile words in each of the far layer's rows: palettes 3, 2 and 1.
FAR_LOOKS = [0x0C] * 7 + [0x08] * 4 + [0x04] * 5
# Which plane each tile of the marks has its picture in: the third is the goal, of colour 2.
MARK_PLANES = (0, 0, 1, 0, 0)


def walk(rom, out):
    world_fields(rom, out.set('WORLD_FIELDS'))
    flight_ground(rom, out.set('FLIGHT_GROUND'))
    palettes = out.set('FLIGHT_PALETTES')
    palettes.stretch(PALETTES, PALETTES + PALETTE_BYTES)
    palettes.stretch(PALETTES_OTHER, PALETTES_OTHER + PALETTE_BYTES)
    out.set('FLIGHT_HORIZON_TILES').stretch(HORIZON_TILES, HORIZON_TILES + TILES_BYTES)
    horizon(rom, out.set('FLIGHT_HORIZON_NEAR'), HORIZON_NEAR, NEAR_COLUMNS, [0] * COLUMN)
    horizon(rom, out.set('FLIGHT_HORIZON_FAR'), HORIZON_FAR, FAR_COLUMNS, FAR_LOOKS)
    out.set('FLIGHT_CREATURE').stretch(CREATURE, CREATURE + TILES_BYTES)
    world_marks(rom, out.set('WORLD_MARKS'))


def world_fields(rom, s):
    """The rows of the world, unpacked. A word for each says where its packed form starts, a bit whether that is in the
    second bank; one row runs on from the first bank into it."""
    for row in range(FIELDS):
        bank = 0xC6 | rom.u8(ROW_BANKS + (row >> 3)) >> (row & 7) & 1
        s.item(row)
        s.add(unpack_row(rom, bank << 16 | rom.u16(ROW_STARTS + 2 * row)))


def unpack_row(rom, at):
    """A byte below $C0 is a field. One from $C0 on says in its low six bits how often the next one comes, less one."""
    start = at
    fields = bytearray()
    while len(fields) < FIELDS:
        value = rom.u8(at)
        at += 1
        if value < KINDS:
            fields.append(value)
            continue
        field = rom.u8(at)
        at += 1
        if field >= KINDS:
            raise ValueError('%06X: a run of the field %02X, which is none' % (at - 1, field))
        fields += bytes([field]) * ((value & 0x3F) + 1)
    if len(fields) != FIELDS:
        raise ValueError('%06X: a row of the world with %d fields' % (start, len(fields)))
    return bytes(fields)


def flight_ground(rom, s):
    """64 dots a tile, two to a byte with the left one in the low half. The high half of all dots of a tile is the same: half
    a byte for each tile, the first in the low half."""
    for tile in range(GROUND_TILES):
        rows = rom.u8(GROUND_ROWS + tile // 2)
        high = (rows >> 4 if tile & 1 else rows & 0x0F) << 4
        dots = bytearray()
        for pair in rom.bytes(GROUND + 32 * tile, 32):
            dots += bytes([pair & 0x0F | high, pair >> 4 | high])
        s.add(bytes(dots))


def horizon(rom, s, first, columns, looks):
    """A layer's picture, column by column from the top down: tile numbers, which here become whole tile words."""
    for column in range(columns):
        for row, number in enumerate(rom.bytes(first + COLUMN * column, COLUMN)):
            s.add(bytes([number, looks[row]]))


def world_marks(rom, s):
    """Five tiles of a byte a row; they become tiles of 16 colours with one plane in use."""
    for tile, plane in enumerate(MARK_PLANES):
        for row in rom.bytes(MARKS + 8 * tile, 8):
            s.add(bytes([0, row] if plane else [row, 0]))
        s.add(bytes(16))
