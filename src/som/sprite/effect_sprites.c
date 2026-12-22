/* Spell effects: the records of the effects' sprites, 64 single ones and 16 groups of four.
 *
 * A single sprite's record, 16 bytes:
 *     +0 flips and size   +1 colours   +2 line   +4 place across   +6 tile
 *     +8 not 0 while taken   +10 number in the sprite table   +11 layer   +12 its group
 * A group's record: +0 the four addresses of its sprites, +8 and +11 as above.
 */
#include "som.h"

enum { SPRITES = 64, GROUPS = 16, RECORD_SIZE = 16, GROUP_OF = 4 };
enum { OFF_SCREEN = 0xFFF0, OFF_LINE = 0xF0 };

/* The last free record that was last used in the same layer; else the last free one; else 0. */
static u16 find_free(u16 first, u16 count, u8 layer)
{
    u16 record = (u16)(first + count * RECORD_SIZE);
    u16 left;

    for (left = count; left != 0; left--) {
        record = (u16)(record - RECORD_SIZE);
        if (rd8(record_head + 8 + record) == 0 && rd8(record_head + 11 + record) == layer) {
            return record;
        }
    }
    record = (u16)(record + count * RECORD_SIZE);
    for (left = count; left != 0; left--) {
        record = (u16)(record - RECORD_SIZE);
        if (rd8(record_head + 8 + record) == 0) {
            return record;
        }
    }
    return 0;
}

static void take(u16 record, u8 layer)
{
    wr8(record_head + 8 + record, 1);
    wr8(record_head + 11 + record, layer);
}

/* Puts a sprite's record and its place in the sprite table's copy off the screen. */
static void move_off_table(u16 sprite)
{
    u16 number = rd16(record_head + 10 + sprite) & 0x00FF;
    u16 entry = (u16)((number << 2) + rd16(effect_sprite_table));

    wr8(record_head + 1 + entry, OFF_LINE);
}

/*
 * @routine C1:3F71 EffectSpriteFindSingle
 * WHAT IT DOES: Finds a free record among the 64 single sprites.
 * HOW: From the last record to the first: one that has the layer already, and if there is
 * none, any free one.
 * WAITS: no.
 * Entry: the layer in A's low byte. Exit: the record; 0 if none is free or the records have no
 * memory.
 */
u16 EffectSpriteFindSingle(u16 layer)
{
    u16 first = rd16(effect_sprites);

    return first == 0 ? 0 : find_free(first, SPRITES, LO(layer));
}

/*
 * @routine C1:3FD0 EffectSpriteFindGroup
 * WHAT IT DOES: Finds a free record among the 16 groups of four sprites.
 * HOW: As for the single ones.
 * WAITS: no.
 * Entry: the layer in A's low byte. Exit: the record; 0 if none is free or the records have no
 * memory.
 */
u16 EffectSpriteFindGroup(u16 layer)
{
    u16 first = rd16(effect_sprite_groups);

    return first == 0 ? 0 : find_free(first, GROUPS, LO(layer));
}

/*
 * @routine C1:402F EffectSpriteTake
 * WHAT IT DOES: Takes a sprite: a single one, or a group of four, as the effect was set up.
 * HOW: Marks the record taken and writes its layer; for a group also in its four sprites.
 * Original bug: after the four sprites it pulls X from the stack too early. The caller then
 * gets the old data bank in X instead of the group, and everything pulled after it is off by
 * two bytes: the data bank becomes the layer, the direct page the return address, and the
 * return goes past the caller. The effects in the game are all set up with single sprites.
 * WAITS: no.
 * Entry: the layer in A's low byte; X, not used. Exit: the record, or 0 if none is free; drop
 * after a group was taken.
 */
struct r_x16_drop EffectSpriteTake(u16 layer, u16 given)
{
    struct r_x16_drop taken = { 0, false };
    u16 slot, sprite;
    u8 left;

    (void)given;
    if (rd8(effect_sprites_single) != 0) {
        taken.x = EffectSpriteFindSingle(layer);
        if (taken.x != 0) {
            take(taken.x, LO(layer));
        }
        return taken;
    }
    taken.x = EffectSpriteFindGroup(layer);
    if (taken.x == 0) {
        return taken;
    }
    take(taken.x, LO(layer));
    slot = taken.x;
    for (left = GROUP_OF; left != 0; left--) {
        sprite = rd16(record_head + slot);
        take(sprite, LO(layer));
        slot = (u16)(slot + 2);
    }
    taken.x = BANK(record_head);                   /* the data bank, pulled in place of X */
    taken.drop = true;
    return taken;
}

/*
 * @routine C1:4090 EffectSpriteHide
 * WHAT IT DOES: Moves a sprite off the screen; it stays taken.
 * HOW: Line -16 in the record, and line $F0 in the copy of the sprite table.
 * WAITS: no.
 * Entry: the sprite's record. Exit: nothing.
 */
void EffectSpriteHide(u16 sprite)
{
    wr16(record_head + 2 + sprite, OFF_SCREEN);
    wr16(record_head + 4 + sprite, 0);
    move_off_table(sprite);
}

/*
 * @routine C1:40BE EffectSpriteFreeOne
 * WHAT IT DOES: Moves a sprite off the screen and frees its record.
 * HOW: As EffectSpriteHide, with the mark for taken cleared as well.
 * WAITS: no.
 * Entry: the sprite's record. Exit: nothing.
 */
void EffectSpriteFreeOne(u16 sprite)
{
    wr16(record_head + 2 + sprite, OFF_SCREEN);
    wr16(record_head + 4 + sprite, 0);
    wr16(record_head + 8 + sprite, 0);
    move_off_table(sprite);
}

/*
 * @routine C1:40E5 EffectSpriteFree
 * WHAT IT DOES: Gives a sprite back that EffectSpriteTake handed out.
 * HOW: A single one at once; a group is marked free first, then its four sprites follow.
 * WAITS: no.
 * Entry: the record. Exit: nothing.
 */
void EffectSpriteFree(u16 record)
{
    u8 left;

    if (rd8(effect_sprites_single) != 0) {
        EffectSpriteFreeOne(record);
        return;
    }
    wr8(record_head + 8 + record, 0);
    for (left = GROUP_OF; left != 0; left--) {
        EffectSpriteFreeOne(rd16(record_head + record));
        record = (u16)(record + 2);
    }
}

/*
 * @routine C1:4118 EffectSpriteShow
 * WHAT IT DOES: Writes a sprite into the copy of the sprite table.
 * HOW: Calls the routine that does it.
 * WAITS: no.
 * Entry: the sprite's record. Exit: nothing.
 */
void EffectSpriteShow(u16 sprite)
{
    EffectSpriteDraw(sprite);
}

/*
 * @routine C1:412A EffectSpriteQueueTable
 * WHAT IT DOES: Puts the copy of the sprite table on the list of transfers.
 * HOW: A record of kind 4 for all $220 bytes, to the table's start. The counter it names, $FF,
 * is none.
 * WAITS: with every transfer record taken, until the vertical blank has sent some.
 * Entry: A, handed back if there is no copy. Exit: only A's high byte: that of the transfer
 * record.
 */
u16 EffectSpriteQueueTable(u16 given)
{
    enum { TO_SPRITES = 4, NO_COUNTER = 0xFF, TABLE_LENGTH = 0x0220 };
    u16 record;

    if (rd16(effect_sprite_table) == 0) {
        return given;
    }
    record = EffectQueueTakeRecord(W(NO_COUNTER, TO_SPRITES));
    wr8(record_head + 4 + record, BANK(record_head));
    wr16(record_head + 2 + record, rd16(effect_sprite_table));
    wr16(record_head + 5 + record, TABLE_LENGTH);
    wr16(record_head + 10 + record, 0);
    return EffectQueueAdd(record);
}
