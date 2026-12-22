"""The packed tiles of three planes, 24 bytes each: SET_HELD_TILES, SET_CASTING_TILES and SET_DIGIT_TILES. All of it lies at the
same places in both versions, and nothing in it is a link."""

TILE = 24

HELD, HELD_END = 0xD40000, 0xD4C000
LISTS, LISTS_END = 0xD43000, 0xD44B92      # in the middle of them: the lists of SET_HELD_FRAMES (object_move.py)
HELD_BEHIND = 8                 # a picture is unpacked as 127 tiles, and that of one spell begins 119 before the end

CASTING, CASTING_END = 0xD0DF00, 0xD0FFD0
CASTING_BANK, CASTING_BANK_END = 0xD00000, 0xD10000
CASTING_LOOKS, SPIRITS = 0xD02A80, 8        # four bytes each; the second is the number of the picture
CASTING_TILES, TILES_A_NUMBER = 64, 2

DIGITS, DIGIT_TILES = 0xD1F100, 50


def walk(rom, out):
    held_tiles(rom, out.set('HELD_TILES'))
    casting_tiles(rom, out.set('CASTING_TILES'))
    out.set('DIGIT_TILES').stretch(DIGITS, DIGITS + DIGIT_TILES * TILE)


def held_tiles(rom, s):
    """The original unpacks 8 tiles behind the last one for the spell whose picture begins so late: what lies there is the table
    shape_held_table. They are added as bytes, so that the picture has all it reads; so are the lists in the middle, into which four
    pictures run."""
    s.stretch(HELD, LISTS)
    s.add(rom.bytes(LISTS, LISTS_END - LISTS))
    s.stretch(LISTS_END, HELD_END)
    s.add(rom.bytes(HELD_END, HELD_BEHIND * TILE))


def casting_tiles(rom, s):
    """64 tiles for each spirit from tile 2n on, n being the number of its picture. The last picture runs over the end of the
    tiles, first into the table shape_frame_lists and then, as the address starts again at 0, into the first bytes of the bank.
    These are added as bytes too."""
    last = max(rom.u8(CASTING_LOOKS + 4 * i + 1) for i in range(SPIRITS))
    needed = (last * TILES_A_NUMBER + CASTING_TILES) * TILE
    behind = needed - (CASTING_BANK_END - CASTING)
    if behind < 0:
        raise ValueError(f'{CASTING_LOOKS:06X}: no picture reaches the end of the tiles at {CASTING_END:06X}')
    s.stretch(CASTING, CASTING_END)
    s.add(rom.bytes(CASTING_END, CASTING_BANK_END - CASTING_END))
    s.add(rom.bytes(CASTING_BANK, behind))
