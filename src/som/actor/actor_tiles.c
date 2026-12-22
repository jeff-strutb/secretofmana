/*
 * The shared store of sprite tiles. Actors with many pictures do not have their tiles in video memory all the
 * time: a picture asks for the blocks of 16 x 16 dots it needs, and each gets one of 77 slots.
 */
#include "som.h"

enum {
    SLOTS = 0x4D,
    SECOND_KIND_SLOTS = 0x30,   /* slots from here on are for the actors that ask second */
    SLOT_FREE = 0x80,
    SLOT_HELD = 0xFE,
    COPIES_A_FRAME = 0x16
};

/*
 * @routine C2:1A81 ActorAskTiles
 * WHAT IT DOES: Asks for the tiles of an actor's picture.
 * HOW: An actor with bit 12 of its look uses the slots from the first on, others those from $30.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the actor's record.
 */
u16 ActorAskTiles(u16 self)
{
    if (rd16(actor_look + self) & 0x1000) {
        return ActorAskTilesFirst(self);
    }
    return ActorAskTilesSecond(self);
}

/*
 * Goes through a picture's sprites and asks for the block of each, until one cannot be had. The picture
 * starts with a word, the count of its sprites in the low byte; four bytes a sprite follow, the last two
 * its tile.
 */
static u16 ask_for_picture(u16 self, bool (*ask)(u16 tile))
{
    u8 count, at = 3, sprite = 0;

    wr16(picture_scratch_4, rd16(actor_picture + self));
    wr8(picture_scratch_5, rd8(actor_picture + 2 + self));
    count = rd8(rd24(picture_scratch_4));
    if (count != 0) {
        wr8(actor_count_scratch, count);
        (void)inc16(picture_scratch_4);
        do {
            if (ask(rd16(rd24(picture_scratch_4) + at) & 0x01FF)) {
                break;
            }
            at += 4;
            sprite++;
        } while (sprite != rd8(actor_count_scratch));
    }
    return rd16(actor_now);
}

/*
 * @routine C2:1A91 ActorAskTilesFirst
 * WHAT IT DOES: Asks for each block of an actor's picture in the slots from the first on.
 * HOW: Reads the count and the sprites' tiles from the picture; stops at the first that finds no slot. The
 * place in the picture is counted in 8 bits.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the actor's record.
 */
u16 ActorAskTilesFirst(u16 self)
{
    return ask_for_picture(self, ActorAskBlockFirst);
}

/*
 * @routine C2:1ACA ActorAskTilesSecond
 * WHAT IT DOES: Asks for each block of an actor's picture in the slots from $30 on.
 * HOW: As the routine before it, with the other way to ask.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the actor's record.
 */
u16 ActorAskTilesSecond(u16 self)
{
    return ask_for_picture(self, ActorAskBlockSecond);
}

/*
 * @routine C2:1B03 ActorAskBlockFirst
 * WHAT IT DOES: Makes sure a block of tiles has a slot, one of those from the first on.
 * HOW: Nothing to do if it is among those in use this frame; else it takes the next slot nobody holds and
 * has the tiles copied there.
 * WAITS: no.
 * Entry: tile, 0 to $1FF. Exit: true if there is no slot, or no room for another copy this frame.
 */
bool ActorAskBlockFirst(u16 tile)
{
    struct r_a8_c slot;

    ActorBlockOfTile(tile);
    if (!ActorFindBlockFirst()) {
        return false;
    }
    slot = ActorFindSlotFirst();
    if (slot.c) {
        return true;
    }
    return ActorTakeSlotFirst(slot.a);
}

/*
 * @routine C2:1B18 ActorAskBlockSecond
 * WHAT IT DOES: Makes sure a block of tiles has a slot, one of those from $30 on.
 * HOW: As the routine before it; only slots that are quite free are taken.
 * WAITS: no.
 * Entry: tile, 0 to $1FF. Exit: true if there is no slot, or no room for another copy this frame.
 */
bool ActorAskBlockSecond(u16 tile)
{
    struct r_a8_c slot;

    ActorBlockOfTile(tile);
    if (!ActorFindBlockSecond()) {
        return false;
    }
    slot = ActorFindSlotSecond();
    if (slot.c) {
        return true;
    }
    return ActorTakeSlotSecond(slot.a);
}

/*
 * @routine C2:1B2D ActorBlockOfTile
 * WHAT IT DOES: Works out the number of the block of 16 x 16 dots a tile belongs to.
 * HOW: 16 tiles make a row; two tiles across and two rows make a block, eight blocks a row.
 * WAITS: no.
 * Entry: tile, its number. Exit: nothing; the block in picture_scratch_1, the tile in picture_scratch_3.
 */
void ActorBlockOfTile(u16 tile)
{
    u16 block;

    wr16(picture_scratch_3, tile);
    wr16(picture_scratch_2, (tile & 0x000F) >> 1);
    block = (rd16(picture_scratch_3) & 0x01E0) >> 2;
    wr16(picture_scratch_1, block | rd16(picture_scratch_2));
}

/* Looks for the block in the slots from `slot` to where those in use end. False if it is there. */
static bool block_is_missing(u8 slot, u32 used)
{
    u8 block = rd8(picture_scratch_1);

    do {
        if (block == rd8(tile_slot_blocks + slot)) {
            return false;
        }
        slot++;
    } while (slot < rd8(used));
    return true;
}

/*
 * @routine C2:1B41 ActorFindBlockFirst
 * WHAT IT DOES: Tells whether a block has no slot yet among the first ones in use.
 * HOW: Looks from slot 0 to where those in use end, at least at one.
 * WAITS: no.
 * Entry: the block in picture_scratch_1. Exit: true if it is not there.
 */
bool ActorFindBlockFirst(void)
{
    return block_is_missing(0, tile_slots_first_end);
}

/*
 * @routine C2:1B53 ActorFindBlockSecond
 * WHAT IT DOES: Tells whether a block has no slot yet among those in use from $30 on.
 * HOW: Looks from slot $30 to where those in use end, at least at one.
 * WAITS: no.
 * Entry: the block in picture_scratch_1. Exit: true if it is not there.
 */
bool ActorFindBlockSecond(void)
{
    return block_is_missing(SECOND_KIND_SLOTS, tile_slots_second_end);
}

/*
 * @routine C2:1B65 ActorFindSlotFirst
 * WHAT IT DOES: Looks for a slot for a block that has none, from the end of the first ones in use.
 * HOW: Any slot will do whose byte has its top bit set and is neither $80 nor $FE. The search goes on to the
 * last of the 77 slots.
 * WAITS: no.
 * Entry: nothing. Exit: the slot and false, or true if there is none, with the last slot's byte.
 */
struct r_a8_c ActorFindSlotFirst(void)
{
    u8 slot = rd8(tile_slots_first_end);
    u8 holds;

    do {
        holds = rd8(tile_slot_blocks + slot);
        if ((holds & 0x80) && holds != SLOT_HELD && holds != SLOT_FREE) {
            return (struct r_a8_c){ slot, false };
        }
        slot++;
    } while (slot != SLOTS);
    return (struct r_a8_c){ holds, true };
}

/*
 * @routine C2:1B7F ActorFindSlotSecond
 * WHAT IT DOES: Looks for a slot for a block that has none, from the end of those in use from $30 on.
 * HOW: Takes the first whose byte is $80, as far as the last of the 77 slots.
 * WAITS: no.
 * Entry: nothing. Exit: the slot and false, or true if there is none, with the last slot's byte.
 */
struct r_a8_c ActorFindSlotSecond(void)
{
    u8 slot = rd8(tile_slots_second_end);
    u8 holds;

    do {
        holds = rd8(tile_slot_blocks + slot);
        if (holds == SLOT_FREE) {
            return (struct r_a8_c){ slot, false };
        }
        slot++;
    } while (slot != SLOTS);
    return (struct r_a8_c){ holds, true };
}

/*
 * Gives a block its slot and puts the copy on the list for the next vertical blank; `used` is where the
 * end of the slots in use is kept. True if the list is full: the block then has the slot but never got its
 * tiles.
 */
static bool take_slot(u8 slot, u32 used)
{
    u8 block = rd8(picture_scratch_1);
    u8 copies, entry, at;
    u16 from, to;

    wr8(tile_block_slots + block, slot);
    wr8(tile_slot_blocks + slot, rd8(picture_scratch_1));
    wr8(picture_scratch_2, slot);
    copies = rd8(tile_copies);
    if (copies >= COPIES_A_FRAME) {
        return true;
    }
    entry = (u8)(copies * 4);
    wr8(picture_scratch_1, entry);
    (void)inc8(tile_copies);
    wr8(used, (u8)(rd8(picture_scratch_2) + 1));
    from = (u16)(rd16(picture_scratch_3) << 5);
    if (from >= 0x2000) {
        from = (u16)(from + 0x2000);
    }
    wr16(tile_copy_from + entry, (u16)(from + 0x2000));
    at = (u8)(rd16(picture_scratch_2) * 2);
    to = (u16)(rd16(tile_slot_tiles + at) << 4);
    entry = rd8(picture_scratch_1);
    wr16(tile_copy_to + entry, (u16)(to + 0x6000));
    return false;
}

/*
 * @routine C2:1B93 ActorTakeSlotFirst
 * WHAT IT DOES: Gives a block one of the first slots and has its tiles copied to video memory.
 * HOW: Notes slot and block in the two tables. The list for the vertical blank has room for 22 copies of two
 * words: where the tiles lie, 32 bytes a tile from $2000 with a gap of $2000 after the first 256, and where
 * they go, by a table of each slot's tile. When the list is full the tables are filled in all the same, but
 * the slot is not counted among those in use.
 * WAITS: no.
 * Entry: slot; the block in picture_scratch_1, the tile in picture_scratch_3. Exit: true if the list is full.
 */
bool ActorTakeSlotFirst(u8 slot)
{
    return take_slot(slot, tile_slots_first_end);
}

/*
 * @routine C2:1BE5 ActorTakeSlotSecond
 * WHAT IT DOES: Gives a block one of the slots from $30 on and has its tiles copied to video memory.
 * HOW: As the routine before it, with the other count of slots in use.
 * WAITS: no.
 * Entry: slot; the block in picture_scratch_1, the tile in picture_scratch_3. Exit: true if the list is full.
 */
bool ActorTakeSlotSecond(u8 slot)
{
    return take_slot(slot, tile_slots_second_end);
}
