"""What the ring menus' logic needs that lies in the cartridge in another form: the angles of the entries, the ailments that
forbid a ring, the points of the items. All three lie at the same place in both versions."""

ANGLE_LISTS = 0xD8FF18          # for each number of entries, 1 to 12, a link to its list of angles, in the same bank
ENTRIES = 12
FULL_TURN = 1024
REFUSALS = 0xD9FD10             # for each ring four bytes: the routine that asks, and the ailments
RINGS = 7
ITEM_POINTS = 0xD04152          # one byte in a record of 16 for each item
ITEM_SIZE = 16
ITEMS = 13


def walk(rom, out):
    angles(rom, out.table('ring_angles', entry=2 * ENTRIES))
    refusals(rom, out.table('ring_refusal_ailments', entry=2))
    points(rom, out.table('item_points', entry=1))


def word(value):
    return bytes((value & 0xFF, value >> 8))


def angles(rom, table):
    """Row n has the angles of n + 1 entries, and 0 behind them, where nobody looks."""
    for row in range(ENTRIES):
        at = ANGLE_LISTS + 2 * row
        first = rom.near(at, rom.u16(at))
        made = b''
        for i in range(row + 1):
            angle = rom.u16(first + 2 * i)
            if angle >= FULL_TURN:
                raise ValueError('%06X: angle %04X is more than a full turn' % (first + 2 * i, angle))
            made += word(angle)
        table.add(made + bytes(2 * (ENTRIES - row - 1)))


def refusals(rom, table):
    for ring in range(RINGS):
        table.add(word(rom.u16(REFUSALS + 4 * ring + 2)))


def points(rom, table):
    for item in range(ITEMS):
        table.add(bytes((rom.u8(ITEM_POINTS + ITEM_SIZE * item),)))
