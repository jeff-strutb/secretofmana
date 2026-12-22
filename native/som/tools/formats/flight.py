"""The pictures of the flight: the creature's parts, the thing that hovers in the sky, and the heroes' icons of the status line.
All of it lies at the same places in both versions."""

# The creature: a table of four links for each part, one for each way it is seen, along the flight and from above. A part
# with one picture is linked straight to it, one with two or three to a list of links.
PART_LISTS = (('first', 0), ('second', 2), ('third', 2), ('fourth', 0), ('fifth', 0), ('last', 3))
CREATURE_ALONG = 0xC0A0B2, 0xC0A2BE     # the lists and pictures, between the tables
CREATURE_ABOVE = 0xC0A2EE, 0xC0A462

HOVER = 0xC2B7DA, 0xC2B8D6

ICONS, ICON_COUNT, ICON_TILES = 0xD2C600, 16, 4      # the three heroes, and the shapes they can be changed into
ICON_BANK, TILE_BYTES = 0xD50000, 32


def walk(rom, out):
    creature(rom, out)
    hover(rom, out)
    icons(rom, out.set('STATUS_ICONS'))


def creature(rom, out):
    """A picture: a byte with the rows in the high and the columns in the low digit, then a tile word for each sprite."""
    pictures = out.set('CREATURE_PICTURES')
    pictures.stretch(*CREATURE_ALONG)
    pictures.stretch(*CREATURE_ABOVE)
    for seen in ('views', 'above'):
        for part, listed in PART_LISTS:
            table = out.table('creature_%s_part_%s' % (part, seen))
            for i in range(table.count):
                to = rom.near(table.at(i), rom.u16(table.at(i)))
                table.link(table.at(i), to, 'CREATURE_PICTURES')
                for number in range(listed):
                    at = to + 2 * number
                    pictures.link(at, rom.near(at, rom.u16(at)), 'CREATURE_PICTURES')


def hover(rom, out):
    """A picture: how many pieces, then for each a byte down, a byte across and a tile word. The two pieces that blink while
    the flight goes in have no number before them."""
    out.set('HOVER_PICTURES').stretch(*HOVER)
    for name in ('flight_hover_pictures', 'flight_hover_blinks'):
        table = out.table(name)
        for i in range(table.count):
            table.link(table.at(i), rom.near(table.at(i), rom.u16(table.at(i))), 'HOVER_PICTURES')


def icons(rom, s):
    """The tiles themselves in place of their numbers: eleven bits for the tile in a bank, three for the bank."""
    for icon in range(ICON_COUNT):
        s.item(icon)
        for tile in range(ICON_TILES):
            word = rom.u16(ICONS + 2 * (icon * ICON_TILES + tile))
            s.add(rom.bytes(ICON_BANK + ((word >> 12 & 7) << 16) + (word & 0x7FF) * TILE_BYTES, TILE_BYTES))
