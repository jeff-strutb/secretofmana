/*
 * actor_tiles.c: the shared store of the big enemies' tiles. Their pictures do not have their tiles among the sprites' all
 * the time: a picture asks for the blocks of 16 by 16 dots it needs, and each gets one of 77 slots.
 */
#include "actor/actor_tiles.h"

#include <string.h>

#include "actor/actor.h"
#include "actor/actor_drawing.h"
#include "actor/actor_picture.h"
#include "data/data.h"
#include "video/video.h"

enum {
    SECOND_SLOTS = 48,          /* from here on are those of the actors without LOOK_FIRST_SLOTS */
    SLOT_HELD = 0xFE,           /* g.tile_slot_blocks: kept for something else */
    BLOCKS = 128                /* of g.actor_sheet */
};

static KEEP u8 block_slots[BLOCKS];     /* the slot each block was given last */
KEEP int actor_blocks_sent;
static KEEP u8 first_end, second_end;   /* behind the last slot in use, of those from 0 on and of those from 48 on */

/*
 * @routine C2:0E6A ActorCopyLineTable
 * WHAT IT DOES: Begins a round: every slot is as the setup scripts left it, and those in use are counted anew.
 */
void ActorSlotsStart(void)
{
    memcpy(g.tile_slot_blocks, g.tile_slot_start_table, TILE_SLOTS);
    first_end = 0;
    second_end = SECOND_SLOTS;
}

void ActorSlotsForget(void)
{
    memset(g.tile_slot_blocks, 0, sizeof g.tile_slot_blocks);
    memset(block_slots, 0, sizeof block_slots);
    first_end = 0;
    second_end = 0;
}

/*
 * @routine C2:1B2D ActorBlockOfTile
 * WHAT IT DOES: The number of the block of 16 by 16 dots a tile belongs to: eight blocks a row, a row of blocks two of tiles.
 */
static int block_of_tile(int tile)
{
    return (tile & 0x0F) >> 1 | (tile & 0x1E0) >> 2;
}

int ActorTileShown(int tile)
{
    return data.tile_slot_tiles[block_slots[block_of_tile(tile)]];
}

void ActorSendSlot(int slot)
{
    enum { ROW = 16 };
    int block = g.tile_slot_blocks[slot];
    int from = block / 8 * (2 * ROW) + block % 8 * 2;
    int to = data.tile_slot_tiles[slot];

    video_tiles(TILES_SPRITES, to, g.actor_sheet[from], 2);
    video_tiles(TILES_SPRITES, to + ROW, g.actor_sheet[from + ROW], 2);
}

/*
 * @routine C2:1B41 ActorFindBlockFirst
 * @routine C2:1B53 ActorFindBlockSecond
 * WHAT IT DOES: Tells whether a block has a slot already among those in use, and looks at one at least.
 */
static bool has_slot(int block, int slot, int end)
{
    do {
        if (g.tile_slot_blocks[slot] == block)
            return true;
    } while (++slot < end);
    return false;
}

/*
 * @routine C2:1B93 ActorTakeSlotFirst
 * @routine C2:1BE5 ActorTakeSlotSecond
 * WHAT IT DOES: Gives a block its slot and sends its tiles there.
 */
static void take_slot(int block, int slot, u8 *end)
{
    block_slots[block] = (u8)slot;
    g.tile_slot_blocks[slot] = (u8)block;
    *end = (u8)(slot + 1);
    ActorSendSlot(slot);
    actor_blocks_sent++;
}

/*
 * @routine C2:1B03 ActorAskBlockFirst
 * @routine C2:1B65 ActorFindSlotFirst
 * WHAT IT DOES: Makes sure a block of tiles has a slot, one of those from the first on.
 * HOW: Any slot behind those in use will do that holds no block and is neither held nor marked as free, which means free
 * for the actors of the second kind. When all 77 are taken the original went on into the variables behind them; here
 * there is none.
 */
bool ActorAskBlockFirst(int tile)
{
    int block = block_of_tile(tile);

    if (has_slot(block, 0, first_end))
        return true;
    for (int slot = first_end; slot < TILE_SLOTS; slot++) {
        u8 holds = g.tile_slot_blocks[slot];

        if (holds > TILE_SLOT_FREE && holds != SLOT_HELD) {
            take_slot(block, slot, &first_end);
            return true;
        }
    }
    return false;
}

/*
 * @routine C2:1B18 ActorAskBlockSecond
 * @routine C2:1B7F ActorFindSlotSecond
 * WHAT IT DOES: The same with the slots from 48 on, of which only those marked as free are taken.
 */
static bool ask_block_second(int tile)
{
    int block = block_of_tile(tile);

    if (has_slot(block, SECOND_SLOTS, second_end))
        return true;
    for (int slot = second_end; slot < TILE_SLOTS; slot++) {
        if (g.tile_slot_blocks[slot] == TILE_SLOT_FREE) {
            take_slot(block, slot, &second_end);
            return true;
        }
    }
    return false;
}

/*
 * @routine C2:1A81 ActorAskTiles
 * @routine C2:1A91 ActorAskTilesFirst
 * @routine C2:1ACA ActorAskTilesSecond
 * WHAT IT DOES: Asks for the block of each sprite of an actor's picture, until one cannot be had.
 */
void ActorAskTiles(Actor *a)
{
    enum { TILE = 0x01FF };
    const PictureHead *head = (const PictureHead *)a->boss.picture;
    const PicturePiece *pieces = (const PicturePiece *)(head + 1);
    bool (*ask)(int tile) = a->boss.look & LOOK_FIRST_SLOTS ? ActorAskBlockFirst : ask_block_second;

    for (int i = 0; i < head->count; i++)
        if (!ask(pieces[i].look & TILE))
            return;
}
