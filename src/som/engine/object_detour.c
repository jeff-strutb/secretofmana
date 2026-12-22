/* A follower who is stuck: looking for a way round what stands before him. */
#include "som.h"

/*
 * A cell is 16 by 16 dots of the map; its number is the row times 128 plus the
 * column. $08 is the cell beside the object that is looked at, $02 the one
 * before that. $0A points at the map, a tile for each cell, and $0D at the four
 * bytes that tell what each tile is like.
 */
enum { BACKWARD = 0x80, SIDE_STEP_SPEED = 3, CELLS_TRIED = 4 };

static u8 next_in(u8 at, u32 count)
{
    at = (u8)(at + 1);
    u8 end = rd8(count);
    return at >= end ? (u8)(at - end) : at;
}

static u8 previous_in(u8 at, u32 count)
{
    at = (u8)(at - 1);
    return at & 0x80 ? (u8)(at + rd8(count)) : at;
}

/* Looks at up to four cells one after the other, each a step further aside, until
   both it and the one before it are free. $05 counts them. */
static struct r_a8_y16_c look_aside(struct r_a8_y16_c (*look_further)(void))
{
    struct r_a8_y16_c found = look_further();
    for (u8 tried = 1; found.c && tried < CELLS_TRIED; tried++) {
        inc8(scratch_f);
        found = look_further();
    }
    return found;
}

/* Sends the object aside for as many frames as the cells it has to pass take. */
static u8 step_aside(u16 object, u32 speed, bool backward, u8 more_frames)
{
    wr8(speed + object, backward ? BACKWARD | SIDE_STEP_SPEED : SIDE_STEP_SPEED);
    u8 cells = rd8(scratch_f);
    u8 twice = (u8)(cells << 1);
    wr8(scratch_f, twice);
    bool carry = twice >> 7;
    u8 frames = add8((u8)(twice << 1), rd8(scratch_f), &carry);
    frames = (u8)(frames + more_frames);
    wr8(object_stun + object, frames);
    return frames;
}

/*
 * @routine C1:B729 ObjectFindDetour
 * WHAT IT DOES: Makes a follower who cannot get on walk round what is in his way.
 * HOW: Takes the map and the tile table of the level he is on, works out the cell
 * he stands in, and goes on by his direction: straight up or down, straight
 * across, or slanting. One who stands still is left alone.
 * WAITS: no.
 * Entry: the object's record. Exit: values nobody wants.
 */
struct r_a8_y16 ObjectFindDetour(u16 y)
{
    u16 object = y;
    wr16(work_a, object);
    u8 plane = rd8(object_plane + object);
    wr8(scratch_e, plane & 3);
    if (plane & 0x80) {
        wr16(scratch_k, 0x4000);
        wr16(scratch_n, 0xBC00);
    } else {
        wr16(scratch_k, 0x0000);
        wr16(scratch_n, 0xB800);
    }
    u16 speed = rd16(object_speed_x + object);
    wr16(scratch_g, speed);
    if (speed == 0) {
        return (struct r_a8_y16){ 0, y };
    }
    wr16(scratch_i, rd16(object_x + object) >> 4);
    u16 row = (u16)((rd16(object_y + object) & 0x0FF0) << 3);
    wr16(scratch_i, row | rd16(scratch_i));
    wr8(scratch_m, 0x7F);
    wr8(scratch_p, 0x7F);
    if (rd8(scratch_g) == 0) {
        return ObjectDetourAcross(object);
    }
    if (rd8(scratch_h) == 0) {
        return ObjectDetourUpDown(object);
    }
    return (struct r_a8_y16){ ObjectDetourTurnBack(object), y };
}

/*
 * @routine C1:B78D ObjectDetourAcross
 * WHAT IT DOES: For one who walks straight up or down: looks to one side for a way
 * past, and walks there.
 * HOW: The side changes each time. The first of four cells that is free, and free
 * before it too, decides: he goes 3 dots a frame aside for 6 frames a cell and 2
 * more. If none is, nothing happens and the other side has its turn next time.
 * WAITS: no.
 * Entry: the object's record. Exit: values nobody wants.
 */
struct r_a8_y16 ObjectDetourAcross(u16 x)
{
    u8 low = rd8(scratch_i);
    wr8(scratch_c, (u8)(low << 1));
    u8 row = (u8)(rd8(scratch_i + 1) << 1 | low >> 7);
    if (rd8(scratch_h) & BACKWARD) {
        row = previous_in(row, layer_1_tiles_y);
    } else {
        row = next_in(row, layer_1_tiles_y);
    }
    wr8(scratch_d, row >> 1);
    wr8(scratch_c, (u8)(rd8(scratch_c) >> 1 | row << 7));

    wr8(scratch_f, 1);
    u8 side = rd8(object_detour_and_hits + x) ^ 1;
    wr8(object_detour_and_hits + x, side);
    bool left = side & 1;
    struct r_a8_y16_c found = look_aside(left ? ObjectDetourLookLeft : ObjectDetourLookRight);
    if (found.c) {
        return (struct r_a8_y16){ found.a, found.y };
    }
    return (struct r_a8_y16){ step_aside(x, object_speed_x, left, 2), found.y };
}

/*
 * @routine C1:B810 ObjectDetourLookLeft
 * WHAT IT DOES: Looks at the cell one further to the left, and the one before it.
 * HOW: One column down, and round the edge of the map if need be.
 * WAITS: no.
 * Entry: the cells in $08 and $02. Exit: c set if one is closed; the rest nobody wants.
 */
struct r_a8_y16_c ObjectDetourLookLeft(void)
{
    return ObjectDetourLookColumn(previous_in(rd8(scratch_i) & 0x7F, layer_1_tiles_x));
}

/*
 * @routine C1:B81E ObjectDetourLookRight
 * WHAT IT DOES: Looks at the cell one further to the right, and the one before it.
 * HOW: One column up, and round the edge of the map if need be.
 * WAITS: no.
 * Entry: the cells in $08 and $02. Exit: c set if one is closed; the rest nobody wants.
 */
struct r_a8_y16_c ObjectDetourLookRight(void)
{
    return ObjectDetourLookColumn(next_in(rd8(scratch_i) & 0x7F, layer_1_tiles_x));
}

/*
 * @routine C1:B82B ObjectDetourLookColumn
 * WHAT IT DOES: Goes to another column with both cells and looks at them.
 * HOW: Puts the column under bit 7 of each cell number, which belongs to the row.
 * WAITS: no.
 * Entry: the column. Exit: c set if a cell is closed; the rest nobody wants.
 */
struct r_a8_y16_c ObjectDetourLookColumn(u8 a)
{
    if (rd8(scratch_i) & 0x80) {
        a |= 0x80;
    }
    wr8(scratch_i, a);
    a &= 0x7F;
    if (rd8(scratch_c) & 0x80) {
        a |= 0x80;
    }
    wr8(scratch_c, a);
    return ObjectDetourLookBoth();
}

/*
 * @routine C1:B83D ObjectDetourLookBoth
 * WHAT IT DOES: Tells if both cells are open to the object.
 * HOW: The one before it first; if that is closed the other is not looked at.
 * WAITS: no.
 * Entry: the cells in $02 and $08. Exit: c set if one is closed; the rest nobody wants.
 */
struct r_a8_y16_c ObjectDetourLookBoth(void)
{
    struct r_a8_y16_c ahead = ObjectDetourLookCell(rd16(scratch_c));
    if (ahead.c) {
        return ahead;
    }
    return ObjectDetourLookCell(rd16(scratch_i));
}

/*
 * @routine C1:B84B ObjectDetourLookCell
 * WHAT IT DOES: Tells if a cell of the map is closed to the object.
 * HOW: The low three bits of the tile's first byte: 3 is closed to all, 1 and 2 to
 * one who is on the other level ($04). Otherwise a tile with a slanting edge, 1
 * in the high half of its third byte, counts as closed too.
 * WAITS: no.
 * Entry: the cell. Exit: c set if it is closed; the rest nobody wants.
 */
struct r_a8_y16_c ObjectDetourLookCell(u16 y)
{
    u16 tile = (u16)(rd8(rd24(scratch_k) + y) << 2);
    u8 floor = rd8(rd24(scratch_n) + tile) & 7;
    if (floor != 0 && floor < 4) {
        if (floor == 3 || (floor ^ rd8(scratch_e)) == 3) {
            return (struct r_a8_y16_c){ 3, tile, true };
        }
    }
    tile = (u16)(tile + 2);
    u8 edge = rd8(rd24(scratch_n) + tile) & 0xF0;
    return (struct r_a8_y16_c){ edge, tile, edge == 0x10 };
}

/*
 * @routine C1:B877 ObjectDetourUpDown
 * WHAT IT DOES: For one who walks straight across: looks above or below for a way
 * past, and walks there.
 * HOW: As ObjectDetourAcross, with 6 frames a cell and 8 more.
 * WAITS: no.
 * Entry: the object's record. Exit: values nobody wants.
 */
struct r_a8_y16 ObjectDetourUpDown(u16 x)
{
    u8 column = rd8(scratch_i) & 0x7F;
    if (rd8(scratch_g) & BACKWARD) {
        column = previous_in(column, layer_1_tiles_x);
    } else {
        column = next_in(column, layer_1_tiles_x);
    }
    if (rd8(scratch_i) & 0x80) {
        column |= 0x80;
    }
    wr8(scratch_c, column);

    wr8(scratch_f, 1);
    u8 side = rd8(object_detour_and_hits + x) ^ 1;
    wr8(object_detour_and_hits + x, side);
    bool up = side & 1;
    struct r_a8_y16_c found = look_aside(up ? ObjectDetourLookUp : ObjectDetourLookDown);
    if (found.c) {
        return (struct r_a8_y16){ found.a, found.y };
    }
    return (struct r_a8_y16){ step_aside(x, object_speed_y, up, 8), found.y };
}

/* The row of the cell in $08. Both cell numbers are left shifted up by one, their
   columns waiting for the new row's lowest bit. */
static u8 take_row(void)
{
    wr8(scratch_c, (u8)(rd8(scratch_c) << 1));
    u8 low = rd8(scratch_i);
    wr8(scratch_i, (u8)(low << 1));
    return (u8)(rd8(scratch_i + 1) << 1 | low >> 7);
}

/*
 * @routine C1:B8F9 ObjectDetourLookUp
 * WHAT IT DOES: Looks at the cell one further up, and the one before it.
 * HOW: One row less, and round the edge of the map if need be.
 * WAITS: no.
 * Entry: the cells in $08 and $02. Exit: c set if one is closed; the rest nobody wants.
 */
struct r_a8_y16_c ObjectDetourLookUp(void)
{
    return ObjectDetourLookRow(previous_in(take_row(), layer_1_tiles_y));
}

/*
 * @routine C1:B90A ObjectDetourLookDown
 * WHAT IT DOES: Looks at the cell one further down, and the one before it.
 * HOW: One row more, and round the edge of the map if need be.
 * WAITS: no.
 * Entry: the cells in $08 and $02. Exit: c set if one is closed; the rest nobody wants.
 */
struct r_a8_y16_c ObjectDetourLookDown(void)
{
    return ObjectDetourLookRow(next_in(take_row(), layer_1_tiles_y));
}

/*
 * @routine C1:B91A ObjectDetourLookRow
 * WHAT IT DOES: Goes to another row with both cells and looks at them.
 * HOW: Shifts the row into both cell numbers, whose low bytes wait shifted up by
 * one: its lowest bit becomes bit 7 there, the rest is the high byte.
 * WAITS: no.
 * Entry: the row. Exit: c set if a cell is closed; the rest nobody wants.
 */
struct r_a8_y16_c ObjectDetourLookRow(u8 a)
{
    wr8(scratch_i + 1, a >> 1);
    wr8(scratch_d, a >> 1);
    wr8(scratch_i, (u8)(rd8(scratch_i) >> 1 | a << 7));
    u8 row_bit = rd8(scratch_i) & 0x80;
    wr8(scratch_c, (u8)(rd8(scratch_c) >> 1 | row_bit));
    return ObjectDetourLookBoth();
}

/*
 * @routine C1:B929 ObjectDetourTurnBack
 * WHAT IT DOES: For one who walks slanting: sends him the other way up or down.
 * HOW: Turns the direction of the speed down round for 32 frames, and starts to
 * count anew how often he is stopped.
 * WAITS: no.
 * Entry: the object's record. Exit: the 32 frames.
 */
u8 ObjectDetourTurnBack(u16 x)
{
    enum { TURNED_FRAMES = 0x20 };

    wr8(object_blocked + x, 0);
    wr8(object_speed_y + x, rd8(object_speed_y + x) ^ BACKWARD);
    wr8(object_stun + x, TURNED_FRAMES);
    return TURNED_FRAMES;
}
