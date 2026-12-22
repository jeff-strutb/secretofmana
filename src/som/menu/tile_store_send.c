/* Sending the shared store of sprite tiles to the video memory again, after another screen has used it. */
#include "som.h"

enum { CHANNEL_6 = 0x40, CHANNEL_7 = 0x80 };

/*
 * @routine DB:F900 SpriteStoreSendAgain
 * WHAT IT DOES: Sends every block of the shared store of sprite tiles that is in use to the video memory.
 * HOW: Sets channels 6 and 7 up for tiles from bank $7F, one for the upper half of a block and one for the
 * lower. Then all 77 slots are gone through; one whose byte has bit 7 is free.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SpriteStoreSendAgain(void)
{
    enum { TWO_BYTES = 1, TO_VMDATA = 0x18, TILES_BANK = 0x7F, SLOTS = 77, FREE = 0x80 };

    wr8(DMAP6, TWO_BYTES);
    wr8(DMAP7, TWO_BYTES);
    wr8(BBAD6, TO_VMDATA);
    wr8(BBAD7, TO_VMDATA);
    wr8(A1B6, TILES_BANK);
    wr8(A1B7, TILES_BANK);
    for (u8 slot = 0; slot != SLOTS; slot++) {
        u8 block = rd8(tile_slot_blocks + slot);
        if (block & FREE) {
            continue;
        }
        wr8(picture_scratch_1, block);
        SpriteStoreSendSlot(slot);
    }
}

/*
 * @routine DB:F936 SpriteStoreSendSlot
 * WHAT IT DOES: Sends one block of 16 by 16 dots to its slot in the video memory.
 * HOW: Eight blocks of 64 bytes stand side by side in work RAM, the lower halves $0200 bytes behind the upper
 * ones. They lie at $7F:2000 to $3FFF and, from block 64 on, at $7F:6000. The slot's first tile comes from a
 * table; the lower half goes 16 tiles further on.
 * WAITS: no.
 * Entry: the slot; the block is at $7E:0268. Exit: nothing.
 */
void SpriteStoreSendSlot(u8 slot)
{
    enum {
        BLOCKS_AT = 0x2000, FIRST_PART = 0x2000, GAP = 0x2000, LOWER_HALF = 0x0200, HALF_BYTES = 0x40,
        SPRITE_TILES = 0x6000, ROW_OF_TILES = 0x0100
    };

    wr8(picture_scratch_2, slot);
    wr16(picture_scratch_3, (u16)((rd16(picture_scratch_1) & 0x00F8) << 2));
    u16 place = (u16)((rd16(picture_scratch_1) & 0x0007) << 1);
    place = (u16)((place + rd16(picture_scratch_3)) << 5);
    if (place >= FIRST_PART) {
        place = (u16)(place + GAP);
    }
    wr16(tile_copy_from, (u16)(place + BLOCKS_AT));

    u8 entry = LO(rd16(picture_scratch_2) << 1);
    wr16(tile_copy_to, (u16)((rd16(tile_slot_tiles + entry) << 4) + SPRITE_TILES));

    wr16(DAS6L, HALF_BYTES);
    wr16(DAS7L, HALF_BYTES);
    u16 from = rd16(tile_copy_from);
    wr16(A1T6L, from);
    wr16(A1T7L, (u16)(from + LOWER_HALF));
    u16 to = rd16(tile_copy_to);
    wr16(VMADDL, to);
    wr8(MDMAEN, CHANNEL_6);
    wr16(VMADDL, (u16)(to + ROW_OF_TILES));
    wr8(MDMAEN, CHANNEL_7);
}
