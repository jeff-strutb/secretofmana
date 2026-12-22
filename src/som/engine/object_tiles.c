/* Object pictures: tiles of 3 planes in ROM made into the 4 planes the screen wants. */
#include "som.h"

enum { PACKED_TILE = 0x18, TILE = 0x20, ROWS = 8, BANK_PICTURES = 0xD4 };

/* One byte of a packed row: planes 0, 1 and 2 follow each other. */
static u8 packed(u8 bank, u16 row, u8 plane)
{
    return rd8(AT(bank, row) + plane);
}

/* On to the next tile. The flags of the second sum are what the routines
   leave behind. */
static struct r_c_v next_tile(u16 *to, u16 *from)
{
    bool carry = false;
    u16 next = add16(*from, PACKED_TILE, &carry);
    bool over = (~*from & next & 0x8000) != 0;
    *to += TILE;
    *from = next;
    return (struct r_c_v){ carry, over };
}

/*
 * @routine C1:C583 ObjectTilesUnpackBySet
 * WHAT IT DOES: Unpacks tiles into work RAM with one of three sets of colours.
 * HOW: Chooses the routine by the high byte: 0 colours 0 to 5, 1 colours 6 to
 * 11, else colours 10 to 15. The packed tiles are read through the data bank,
 * which the one caller has set to D4.
 * WAITS: no.
 * Entry: how many tiles in the low byte and the set in the high one, the place
 * behind $7E:2000 they go to, the packed tiles in bank D4. Exit: nothing.
 */
void ObjectTilesUnpackBySet(u16 set_and_count, u16 to, u16 from)
{
    u8 set = HI(set_and_count);

    wr8(scratch_i, LO(set_and_count));
    if (set == 0) {
        (void)ObjectTilesColoursFirst(to, from, BANK_PICTURES);
    } else if (set == 1) {
        (void)ObjectTilesColoursSecond(to, from, BANK_PICTURES);
    } else {
        (void)ObjectTilesColoursThird(to, from, BANK_PICTURES);
    }
}

/*
 * @routine C1:C599 ObjectTilesUnpack
 * WHAT IT DOES: Unpacks the tiles of an object into the room its record has in work RAM.
 * HOW: The record's number (its offset over 512) times 4096 is added to the
 * place in $00. The number, less 3 when it is 3 or more, also chooses the
 * colours: the first of three objects gets 0 to 5, the second 6 to 11, the
 * third 10 to 15.
 * WAITS: no.
 * Entry: the bank of the packed tiles, the record's offset, the packed tiles' address; $00 the place in the
 * object's room, a multiple of 256; $08 how many tiles. Exit: the flags of the
 * last sum.
 */
struct r_c_v ObjectTilesUnpack(u8 bank, u16 object, u16 from)
{
    struct r_c_v flags;

    wr16(scratch_c, object);
    u8 number = rd8(scratch_d) >> 1;
    wr8(scratch_e, number);
    wr8(scratch_b, (u8)(number << 4) | rd8(scratch_b));
    wr8(scratch_a, 0);
    u16 to = rd16(scratch_a);
    u8 set = rd8(scratch_e);
    if (set >= 3) {
        set -= 3;
    }
    if (set == 0) {
        flags = ObjectTilesColoursFirst(to, from, bank);
    } else if (set == 1) {
        flags = ObjectTilesColoursSecond(to, from, bank);
    } else {
        flags = ObjectTilesColoursThird(to, from, bank);
    }
    return flags;
}

/*
 * @routine C1:C5D1 ObjectTilesColoursFirst
 * WHAT IT DOES: Unpacks tiles so that their colours are 0 to 5.
 * HOW: Colours 0 to 5 stay as they are, 6 and 7 become 0; plane 3 is empty.
 * The original has the eight rows written out.
 * WAITS: no.
 * Entry: the place behind $7E:2000, the packed tiles in bank db, $08 how
 * many (0 counts as 256). Exit: the flags of the last sum.
 */
struct r_c_v ObjectTilesColoursFirst(u16 to, u16 from, u8 db)
{
    struct r_c_v flags;

    do {
        for (int i = 0; i < ROWS; i++) {
            u16 row = (u16)(3 * i);
            u32 out = (u32)to + 2u * (u32)i;
            u8 middle = packed(db, from, (u8)(row + 1));
            u8 upper = packed(db, from, (u8)(row + 2));
            u8 kept = (u8)~(middle & upper);
            wr8(scratch_a, kept);
            kept &= packed(db, from, (u8)row);
            wr8(object_tile_rooms + out, kept);
            middle = packed(db, from, (u8)(row + 1));
            middle &= rd8(scratch_a);
            wr8(object_tile_rooms + 1 + out, middle);
            upper = packed(db, from, (u8)(row + 2));
            upper &= rd8(scratch_a);
            wr8(object_tile_rooms + 16 + out, upper);
            wr8(object_tile_rooms + 17 + out, 0);
        }
        flags = next_tile(&to, &from);
    } while (dec8(scratch_i) != 0);
    return flags;
}

/*
 * @routine C1:C731 ObjectTilesColoursSecond
 * WHAT IT DOES: Unpacks tiles so that their colours are 6 to 11.
 * HOW: Colours 1 to 6 become 6 to 11, 7 becomes 0 and 0 becomes 1. The original
 * has the eight rows written out.
 * WAITS: no.
 * Entry: the place behind $7E:2000, the packed tiles in bank db, $08 how
 * many (0 counts as 256). Exit: the flags of the last sum.
 */
struct r_c_v ObjectTilesColoursSecond(u16 to, u16 from, u8 db)
{
    struct r_c_v flags;

    do {
        for (int i = 0; i < ROWS; i++) {
            u16 row = (u16)(3 * i);
            u32 out = (u32)to + 2u * (u32)i;
            u8 lower = packed(db, from, (u8)row);
            wr8(object_tile_rooms + out, (u8)~lower);
            u8 differ = lower ^ packed(db, from, (u8)(row + 1));
            wr8(object_tile_rooms + 1 + out, differ);
            u8 upper = (u8)~packed(db, from, (u8)(row + 2));
            upper &= rd8(object_tile_rooms + 1 + out);
            wr8(object_tile_rooms + 16 + out, upper);
            u8 both = packed(db, from, (u8)row);
            both &= packed(db, from, (u8)(row + 1));
            both ^= packed(db, from, (u8)(row + 2));
            wr8(object_tile_rooms + 17 + out, both);
        }
        flags = next_tile(&to, &from);
    } while (dec8(scratch_i) != 0);
    return flags;
}

/*
 * @routine C1:C8A9 ObjectTilesColoursThird
 * WHAT IT DOES: Unpacks tiles so that their colours are 10 to 15.
 * HOW: Colours 0 to 5 become 10 to 15, 6 and 7 become 0. The original has the
 * eight rows written out.
 * WAITS: no.
 * Entry: the place behind $7E:2000, the packed tiles in bank db, $08 how
 * many (0 counts as 256). Exit: the flags of the last sum.
 */
struct r_c_v ObjectTilesColoursThird(u16 to, u16 from, u8 db)
{
    struct r_c_v flags;

    do {
        for (int i = 0; i < ROWS; i++) {
            u16 row = (u16)(3 * i);
            u32 out = (u32)to + 2u * (u32)i;
            u8 middle = packed(db, from, (u8)(row + 1));
            u8 upper = packed(db, from, (u8)(row + 2));
            u8 kept = (u8)~(middle & upper);
            wr8(object_tile_rooms + 17 + out, kept);
            kept &= packed(db, from, (u8)row);
            wr8(object_tile_rooms + out, kept);
            wr8(object_tile_rooms + 1 + out, (u8)~packed(db, from, (u8)(row + 1)));
            u8 differ = packed(db, from, (u8)(row + 1));
            differ ^= packed(db, from, (u8)(row + 2));
            wr8(object_tile_rooms + 16 + out, differ);
        }
        flags = next_tile(&to, &from);
    } while (dec8(scratch_i) != 0);
    return flags;
}
