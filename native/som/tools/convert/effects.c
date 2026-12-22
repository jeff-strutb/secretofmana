/* effects.c: what the spell effects drawn with sprites look like: the tables effect_looks and effect_tile_blocks. */
#include "convert.h"

#define PICTURES ((Place)0xD40000)              /* packed tiles of 24 bytes, SET_HELD_TILES */
#define COLOURS ((Place)0xD1F600)               /* effect_colours, rows of five */
#define OBJECT_COLOURS ((Place)0xC81000)        /* object_colour_sets, rows of fifteen */
enum { PACKED_TILE = 24, NO_TARGET_COLOURS = 0xFF, BLOCK = 3 /* bytes of a block of tiles */ };

/* The records of 16 bytes, in the order of enum EffectLook (src/sprite/effects.h). Both versions have them, and all they
   lead to, at the same places. */
static const Place looks[] = { 0xDCF81E, 0xDCF8A3, 0xDCF8D7, 0xDCFAFD, 0xDCFB0D, 0xDCFB1D, 0xDCFB2D, 0xDCFC32, 0xDCFD4A, 0xDCFE72 };

/* Which row of a table of rows of `size` bytes from `first` on `place` is. */
static unsigned row(Place at, Place place, Place first, int size, int rows)
{
    Place from_first = place - first;

    if (from_first < 0 || from_first % size || from_first / size >= rows)
        stop("%06llX: %06llX is not the start of a row from %06llX on", (unsigned long long)at, (unsigned long long)place,
             (unsigned long long)first);
    return (unsigned)(from_first / size);
}

/* A record as a struct EffectLookRow. The original's:
   +0 tiles   +1 the packed pictures, in bank D4   +3 blocks   +4 their list   +6 how the colours change: its own in the low
   half, the blending in the high one   +7 frames between its own steps   +8 its colours, in bank D1   +10 frames between the
   blending's steps   +11 the blending: bit 7 takes away, 6 halves, the low five the strength; 0 for none   +12 the targets'
   colours, in bank C8, 0 for none   +14 the sound   +15 heard from the first target if not 0 */
static Bytes look(const Source *rom, Place at, unsigned first_block, unsigned blocks)
{
    const uint8_t *r = bytes_at(rom, at, 16);
    const unsigned motion = r[6], blend = r[11], target = u16_at(rom, at + 12);
    unsigned target_row = NO_TARGET_COLOURS;
    Bytes made = { 0 };

    if ((motion & 15) > 3 || motion >> 4 > 7)
        stop("%06llX: colours that change in the unknown way %02X", (unsigned long long)at + 6, motion);
    if (target) {
        target_row = row(at + 12, near_to(OBJECT_COLOURS, target), OBJECT_COLOURS, 30, 0x100);
        if (target_row == NO_TARGET_COLOURS)
            stop("%06llX: the row that means none", (unsigned long long)at + 12);
    }
    put16(&made, row(at + 1, near_to(PICTURES, u16_at(rom, at + 1)), PICTURES, PACKED_TILE, 0x800));
    put8(&made, r[0]);
    put8(&made, first_block);
    put8(&made, blocks);
    put8(&made, row(at + 8, near_to(COLOURS, u16_at(rom, at + 8)), COLOURS, 10, 0x100));
    put_bytes(&made, (uint8_t[]){ motion & 15, r[7], (uint8_t)target_row, blend != 0, (uint8_t)(blend >> 7), blend >> 6 & 1, blend & 31,
                                  (uint8_t)(motion >> 4), r[10], r[14], r[15] != 0 }, 11);
    return made;
}

void walk_effects(const Source *rom)
{
    struct { Place at; unsigned first, count; } lists[COUNT(looks)];
    int list_count = 0;
    unsigned first = 0;
    Part *table = out_table("effect_looks", 17), *blocks = out_table("effect_tile_blocks", BLOCK);

    for (int i = 0; i < COUNT(looks); i++) {
        const unsigned count = u8_at(rom, looks[i] + 3);
        const Place at = near_to(looks[i], u16_at(rom, looks[i] + 4));
        int n = 0;

        while (n < list_count && lists[n].at != at)
            n++;
        if (n == list_count) {
            lists[n].at = at;
            lists[n].first = first;
            lists[n].count = count;
            list_count++;
            first += count;
            table_add(blocks, bytes_at(rom, at, count * BLOCK), count * BLOCK);
        } else if (lists[n].count != count) {
            stop("%06llX: the blocks at %06llX have two lengths", (unsigned long long)looks[i], (unsigned long long)at);
        }
        Bytes made = look(rom, looks[i], lists[n].first, lists[n].count);
        table_add(table, made.data, made.count);
    }
}
