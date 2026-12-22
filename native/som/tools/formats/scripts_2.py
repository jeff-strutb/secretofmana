"""What the spell effects drawn with sprites look like: the tables effect_looks and effect_tile_blocks."""

import struct

PICTURES = 0xD40000         # packed tiles of 24 bytes, SET_HELD_TILES
PACKED_TILE = 24
COLOURS = 0xD1F600          # effect_colours, rows of five
OBJECT_COLOURS = 0xC81000   # object_colour_sets, rows of fifteen
NO_TARGET_COLOURS = 0xFF
BLOCK = 3                   # bytes of a block of tiles

# The records of 16 bytes, in the order of enum EffectLook (src/sprite/effects.h). Both versions have them, and all they
# lead to, at the same places.
LOOKS = (0xDCF81E, 0xDCF8A3, 0xDCF8D7, 0xDCFAFD, 0xDCFB0D, 0xDCFB1D, 0xDCFB2D, 0xDCFC32, 0xDCFD4A, 0xDCFE72)


def walk(rom, out):
    looks = out.table('effect_looks', entry=17)
    blocks = out.table('effect_tile_blocks', entry=BLOCK)
    lists = {}                              # address of a list of blocks -> its first block and how many it has
    first = 0
    for at in LOOKS:
        count = rom.u8(at + 3)
        blocks_at = rom.near(at, rom.u16(at + 4))
        if blocks_at not in lists:
            lists[blocks_at] = (first, count)
            blocks.add(rom.bytes(blocks_at, count * BLOCK))
            first += count
        elif lists[blocks_at][1] != count:
            raise ValueError(f'{at:06X}: the blocks at {blocks_at:06X} have two lengths')
        looks.add(look(rom, at, *lists[blocks_at]))


def look(rom, at, first_block, blocks):
    """A record as a struct EffectLookRow. The original's:
    +0 tiles   +1 the packed pictures, in bank D4   +3 blocks   +4 their list   +6 how the colours change: its own in the low
    half, the blending in the high one   +7 frames between its own steps   +8 its colours, in bank D1   +10 frames between the
    blending's steps   +11 the blending: bit 7 takes away, 6 halves, the low five the strength; 0 for none   +12 the targets'
    colours, in bank C8, 0 for none   +14 the sound   +15 heard from the first target if not 0"""
    motion = rom.u8(at + 6)
    blend = rom.u8(at + 11)
    if motion & 15 > 3 or motion >> 4 > 7:
        raise ValueError(f'{at + 6:06X}: colours that change in the unknown way {motion:02X}')
    target = rom.u16(at + 12)
    target_row = NO_TARGET_COLOURS
    if target:
        target_row = row(at + 12, OBJECT_COLOURS & 0xFF0000 | target, OBJECT_COLOURS, 30)
        if target_row == NO_TARGET_COLOURS:
            raise ValueError(f'{at + 12:06X}: the row that means none')
    return struct.pack(
        '<H15B',
        row(at + 1, PICTURES | rom.u16(at + 1), PICTURES, PACKED_TILE, 0x800), rom.u8(at), first_block, blocks,
        row(at + 8, COLOURS & 0xFF0000 | rom.u16(at + 8), COLOURS, 10), motion & 15, rom.u8(at + 7), target_row,
        blend != 0, blend >> 7, blend >> 6 & 1, blend & 31, motion >> 4, rom.u8(at + 10), rom.u8(at + 14),
        rom.u8(at + 15) != 0)


def row(at, place, first, size, rows=0x100):
    """Which row of a table of rows of `size` bytes from `first` on `place` is."""
    number, rest = divmod(place - first, size)
    if rest or not 0 <= number < rows:
        raise ValueError(f'{at:06X}: {place:06X} is not the start of a row from {first:06X} on')
    return number
