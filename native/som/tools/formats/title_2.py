"""The opening: its tables as one TitleTables (src/title/title_data.h), its texts, tiles and the packed scenery.

Most of it lies in one packed block, which the original unpacks to 7E5000. The numbers below are places in that block. In the
Japanese version all that follows the texts lies 11 bytes (hexadecimal) further on.
"""

TILE = 32                       # bytes of a tile of 16 colours
SCREEN = 29 * 32                # tile numbers of a screen


def walk(rom, out):
    block = rom.unpack(rom.ver(0xC7B480, 0xC7B4C0))
    if len(block) != rom.ver(0x1BE6, 0x1BF7):
        raise ValueError('C7B480: the block of the opening has %X bytes' % len(block))

    tables = out.set('TITLE_TABLES')
    tables.add(make_tables(block, rom.ver(0, 0x11)))

    texts = 0x09F8
    out.set('TITLE_PROLOGUE').add(text_lines(block, texts))
    out.set('TITLE_MAKERS').add(text_lines(block, texts + rom.ver(0x01BE, 0x01B1)))

    letters = rom.unpack(0xDCE800) + rom.unpack(0xC7C1C0)
    out.set('TITLE_LETTERS').add(sized(letters, 128 * TILE, 'the letters'))
    # the last lines of the two tile maps, which the original uses for the tiles of the flyers: 6 and 3
    out.set('TITLE_FLYER_TILES').add(part(block, 0x0000, 6 * TILE) + part(block, 0x00C0, 3 * TILE))
    out.set('TITLE_SKY_TILES').add(part(block, 0x0200, 46 * TILE))
    out.set('TITLE_PICTURE_TILES').add(part(block, 0x07C0, 17 * TILE))
    out.set('TITLE_PANEL_TILES').add(sized(rom.unpack(0xDCF240), 512 * 16, 'the tiles of the panel'))

    # read bit by bit; the end is where the last of the picture's numbers was found to end
    out.set('TITLE_SCENERY').stretch(rom.ver(0xD2E536, 0xC7C500), rom.ver(0xD2FDFE, 0xC7FAE3))


def make_tables(block, moved):
    """One TitleTables, field by field in the order of the struct."""
    colours = lambda at, count: part(block, at, 2 * count)
    fields = [
        part(block, 0x14A6 + moved, 2 * SCREEN),                            # screens
        colours(0x0120, 14),                                                # text_colours
        colours(0x0140, 8),                                                 # flyer_colours
        flyer_shapes(block, 0x0F26 + moved),
        b''.join(colours(at + moved, 32) for at in (0x0DA0, 0x0DE0, 0x0E20)),       # fade
        b''.join(ramp(block, at + moved) for at in (0x0C93, 0x0CC7, 0x0CFB)),
        part(block, 0x0FCA + moved, 64),                                    # block_steps
        part(block, 0x09E0, 8 * 3),                                         # colour_distances
        part(block, 0x10C8 + moved, SCREEN),                                # picture
        colours(0x01A0, 15),                                                # picture_colours
        colours(0x0160, 15),                                                # star_colours
        colours(0x0180, 15),                                                # panel_sprite_colours
        colours(0x0150, 3),                                                 # panel_colours
        colours(0x01C0, 16),                                                # band_colours
        band_lines(block, 0x0ECD + moved),
        figures(block, 0x0EEE + moved),
        part(block, 0x1028 + moved, 9 * 2),                                 # panel_places
        part(block, 0x103A + moved, 4),                                     # panel_frame_tiles
    ]
    return b''.join(fields)


def flyer_shapes(block, at):
    """Ten places of shapes, counted from the table's begin; a shape is nine pairs, down and right in six bits each. The
    upper two bits of the pair, one byte against the other, turn the sprite over: 40 across, 80 down."""
    made = bytearray()
    for frame in range(10):
        shape = at + word(block, at + 2 * frame)
        for i in range(9):
            down, right = part(block, shape + 2 * i, 2)
            made += bytes((down & 0x3F, right & 0x3F)) + flips(down ^ right)
    return bytes(made)


def figures(block, at):
    """Three figures of four sprites: down, right, and the tile with the same two bits for its flips."""
    made = bytearray()
    for i in range(3 * 4):
        down, right, tile = part(block, at + 3 * i, 3)
        made += bytes((down, right)) + flips(tile) + bytes((tile & 0x3F,))
    return bytes(made)


def flips(bits):
    return bytes((bits >> 6 & 1, bits >> 7 & 1))


def ramp(block, at):
    """A colour line by line, as pairs of a number of lines and the colour. After four of these comes a stretch of
    eight lines with a colour each: these."""
    head = part(block, at, 13)
    if (head[0], head[3], head[6], head[9], head[12]) != (0x0F, 0x08, 0x61, 0x1F, 0x88):
        raise ValueError('byte %X of the opening: no table of a text colour' % at)
    return part(block, at + 13, 8 * 2)


def band_lines(block, at):
    """Sixteen pairs: how many lines, and the number of the colour to be set, always 0. Then a 0."""
    pairs = part(block, at, 16 * 2 + 1)
    if any(pairs[1::2]) or pairs[32] != 0 or 0 in pairs[0:32:2]:
        raise ValueError('byte %X of the opening: no table of the bands of the sky' % at)
    return pairs[0:32:2]


def text_lines(block, at):
    """Lines of text: the number of blanks before it, never 0, the letters, a 0. A 0 in place of the number ends them."""
    first = at
    while part(block, at, 1)[0] != 0:
        blanks = block[at]
        end = block.index(0, at + 1)
        if blanks + end - at - 1 > 32:
            raise ValueError('byte %X of the opening: a line of text is too long' % at)
        at = end + 1
    return part(block, first, at + 1 - first)


def word(block, at):
    low, high = part(block, at, 2)
    return low | high << 8


def part(block, at, count):
    data = bytes(block[at:at + count])
    if len(data) != count:
        raise ValueError('byte %X of the opening: the block ends too early' % at)
    return data


def sized(data, count, what):
    if len(data) != count:
        raise ValueError('%s: %X bytes, not %X' % (what, len(data), count))
    return data
