/* Walking on the map: whether an object may take its step, and sliding along slanting edges and corners. */
#include "som.h"

/*
 * What the routines of this file share in the direct page:
 *   $02      what stopped the object: 4 to 7 a slanting edge, 8 or 9 the corner of
 *            a wall it can slip round, 0 plain wall
 *   $03      how far the object still reaches from the point looked at
 *   $04 $05  the point inside its cell, across and down, 0 to 15
 *   $06 $07  what the cell's tile is like: its slanting edge, its floor
 *   $08      the cell: its row times 128 plus its column
 *   $0A $0D  pointers to the map and to the four bytes for each tile
 *   $10      the object's record
 *   $12 $14  its place across and down
 *   $1A $1B  its width; the level it is on
 *   $1C $1D  not 0 once it slid across, or down
 *   $1E $1F  its step across and down, bit 7 to the left or up
 */
enum {
    BACKWARD = 0x80,
    BASE_HEIGHT = 8,            /* of the ground an object takes up */
    CORNER_SAME_SIGN = 8,       /* round the corner with bit 7 of the step as it is */
    CORNER_OTHER_SIGN = 9,      /* and with it turned over */
    OTHER_OBJECTS = 0x600       /* the records before this are the three heroes */
};

/* The solid half of a tile with a slanting edge. */
enum { SOLID_LOWER_LEFT = 4, SOLID_UPPER_RIGHT = 5, SOLID_UPPER_LEFT = 6, SOLID_LOWER_RIGHT = 7 };

/* A place after a step whose bit 7 is the direction, round the edge of the map. */
static u16 step_from(u32 place, u8 step, u32 map_size)
{
    u16 at = rd16(place);
    if (step & BACKWARD) {
        at = (u16)(at - (step & 0x7F));
        if (at & 0x8000) {
            at = (u16)(at + rd16(map_size));
        }
    } else {
        at = (u16)(at + step);
        u16 size = rd16(map_size);
        if (at >= size) {
            at = (u16)(at - size);
        }
    }
    return at;
}

/* A step with its direction in bit 7, as a number below 0 in two's complement. */
static u8 signed_step(u8 step)
{
    return step & BACKWARD ? (u8)((step ^ 0x7F) + 1) : step;
}

/* Notes the floor and the slanting edge of a cell's tile. */
static void read_cell(u16 cell)
{
    u16 tile = (u16)(rd8(rd24(scratch_k) + cell) << 2);
    u32 kinds = rd24(scratch_n);
    wr8(scratch_h, rd8(kinds + tile));
    u8 edge = rd8(kinds + tile + 2);
    wr8(scratch_g, edge);
    if ((edge & 0xF0) != 0x10) {
        wr8(scratch_g, 0);
    }
}

/* Floor 3 is a wall for all, 1 and 2 for one on the other level. */
static bool cell_is_wall(void)
{
    u8 floor = rd8(scratch_h) & 7;
    if (floor == 0 || floor >= 4) {
        return false;
    }
    return floor == 3 || ((floor ^ rd8(work_l)) & 3) == 3;
}

/*
 * @routine C1:B93E ObjectCheckStep
 * WHAT IT DOES: Tells if an object is stopped on its way, and lets it slide where it can.
 * HOW: Looks first at the tile its middle would come to. Tiles from number $4D on
 * are only for the hero a player leads, or for the others too where bit 14 of the
 * tile's first word is set; bit 12 closes a tile to all but the heroes. While an
 * event runs, or $E01C of the record is set, they are closed to these too (the
 * first kind only while $FF is 0). On a tile with bit 3, where one changes level,
 * nothing else is looked at. Then come the edges.
 * WAITS: no.
 * Entry: the values listed at the top of the file. Exit: true if it is stopped;
 * the step in $1E, $1F as it may be taken.
 */
bool ObjectCheckStep(void)
{
    u16 across = step_from(work_c, rd8(work_o) & 0x8F, map_wrap_width);
    wr16(scratch_i, across >> 4);
    u16 down = step_from(object_now, rd8(work_p) & 0x8F, map_wrap_height);
    u16 cell = (u16)((down & 0x0FF0) << 3 | rd16(scratch_i));
    u8 tile = rd8(rd24(scratch_k) + cell);
    wr16(scratch_a, tile);
    u32 kind = rd24(scratch_n) + (u16)(tile << 2);
    u16 object = rd16(work_a);

    if (tile >= rd8(event_field_first)) {
        if (object >= OTHER_OBJECTS) {
            return true;
        }
        if (rd8(object_player + object) == 0) {
            if (!(rd16(kind) & 0x4000)) {
                return true;
            }
        } else if (rd8(leave_state) == 0) {
            u8 event = rd8(event_state);
            if (event | rd8(object_deed + object)) {
                return true;
            }
        }
    }

    u16 bits = rd16(kind);
    if (bits & 0x1000) {
        if (object >= OTHER_OBJECTS) {
            return true;
        }
        u8 event = rd8(event_state);
        if (event | rd8(object_deed + object)) {
            return true;
        }
    } else if (bits & 0x08) {
        return false;
    }
    return ObjectCheckEdges();
}

enum slide { STOPPED, SLIDE_BESIDE, SLIDE_ONLY_ASIDE };

/* The object is stopped by what $02 says: turns its step `way` into one aside, if it
   can slide. Along a slanting edge it keeps both, round a corner it only goes
   aside. `slid` counts it. The edges are those along which the step aside has the
   same sign, going forward and going back. */
static enum slide turn_step(u32 way, u32 aside, u32 slid, u8 same_forward, u8 same_back)
{
    u8 stop = rd8(scratch_c);
    u8 step = rd8(way);
    bool back = step & BACKWARD;
    bool same = stop == CORNER_SAME_SIGN || stop == (back ? same_back : same_forward);
    bool other = stop == CORNER_OTHER_SIGN || stop == (back ? SOLID_UPPER_LEFT : SOLID_LOWER_RIGHT);
    if (!same && !other) {
        wr8(way, 0);
        return STOPPED;
    }
    wr8(aside, same ? step : step ^ BACKWARD);
    bool corner = stop >= CORNER_SAME_SIGN;
    if (corner) {
        wr8(way, 0);
    }
    inc8(slid);
    return corner ? SLIDE_ONLY_ASIDE : SLIDE_BESIDE;
}

/*
 * @routine C1:B9EA ObjectCheckAcross
 * WHAT IT DOES: Tells if an object can go on to the left or right, and else turns
 * its step into one up or down where it can slide.
 * HOW: Looks at the side ahead, half its width and the step away, from 4 dots
 * below its place upwards. Stopped at a slanting edge it gets a step down of the
 * same length beside the one it has, and both are checked; at a corner it gets
 * the step down alone. The step down it already has is added in two's complement
 * but then read as a direction bit and a length, so a step up of n dots, more
 * than 4, looks 132 - n dots up instead of n - 4: an original slip.
 * WAITS: no.
 * Entry: the steps in $1E and $1F; true to be told only, without sliding. Exit:
 * true if it is stopped.
 */
bool ObjectCheckAcross(bool c)
{
    u8 half = rd8(work_k) >> 1;
    u16 across = step_from(work_c, (u8)(half + rd8(work_o)), map_wrap_width);
    wr16(scratch_e, across);
    wr16(scratch_i, across >> 4);
    u16 down = step_from(object_now, (u8)(signed_step(rd8(work_p)) + 4), map_wrap_height);
    u8 across_low = rd8(scratch_e);
    wr16(scratch_e, W(down, across_low) & 0x0F0F);
    u16 cell = (u16)((down & 0x0FF0) << 3 | rd16(scratch_i));
    wr16(scratch_i, cell);
    read_cell(cell);

    if (!ObjectProbeUpwards()) {
        return false;
    }
    if (c) {
        return true;
    }
    switch (turn_step(work_o, work_p, work_n, SOLID_UPPER_RIGHT, SOLID_LOWER_LEFT)) {
    case SLIDE_ONLY_ASIDE:
        return ObjectCheckUpDown(true);
    case SLIDE_BESIDE:
        return ObjectCheckSlanting();
    default:
        return true;
    }
}

/*
 * @routine C1:BAE2 ObjectCheckUpDown
 * WHAT IT DOES: Tells if an object can go on up or down, and else turns its step
 * into one across where it can slide.
 * HOW: Looks at the side ahead, 4 dots and the step away, from its right end
 * leftwards. Else as ObjectCheckAcross.
 * WAITS: no.
 * Entry: the steps in $1E and $1F; true to be told only, without sliding. Exit:
 * true if it is stopped.
 */
bool ObjectCheckUpDown(bool c)
{
    u16 down = step_from(object_now, (u8)(rd8(work_p) + 4), map_wrap_height);
    wr16(scratch_e, down);
    wr16(scratch_i, (u16)((down & 0x0FF0) << 3));
    wr8(scratch_a, signed_step(rd8(work_o)));
    u8 half = rd8(work_k) >> 1;
    u8 right_end = (u8)(half + rd8(scratch_a));
    u16 across;
    if (right_end & 0x80) {
        across = (u16)(rd16(work_c) + (0xFF00 | right_end));
        if (across & 0x8000) {
            across = (u16)(across + rd16(map_wrap_width));
        }
    } else {
        across = step_from(work_c, right_end, map_wrap_width);
    }
    u8 down_low = rd8(scratch_e);
    wr16(scratch_e, W(down_low, across) & 0x0F0F);
    u16 cell = (u16)((across >> 4 & 0x7F) | rd16(scratch_i));
    wr16(scratch_i, cell);
    read_cell(cell);

    if (!ObjectProbeLeftwards()) {
        return false;
    }
    if (c) {
        return true;
    }
    switch (turn_step(work_p, work_o, work_m, SOLID_LOWER_LEFT, SOLID_UPPER_RIGHT)) {
    case SLIDE_ONLY_ASIDE:
        return ObjectCheckAcross(true);
    case SLIDE_BESIDE:
        return ObjectCheckSlanting();
    default:
        return true;
    }
}

/*
 * @routine C1:BBE3 ObjectCheckEdges
 * WHAT IT DOES: Tells if an object's step is stopped by what lies ahead of it.
 * HOW: A step in one direction may slide; a slanting one is tried in its parts. No
 * step at all counts as stopped.
 * WAITS: no.
 * Entry: the steps in $1E and $1F. Exit: true if it is stopped.
 */
bool ObjectCheckEdges(void)
{
    if (rd8(work_o) == 0) {
        if (rd8(work_p) == 0) {
            return true;
        }
        return ObjectCheckUpDown(false);
    }
    if (rd8(work_p) != 0) {
        return ObjectCheckSlanting();
    }
    return ObjectCheckAcross(false);
}

/*
 * @routine C1:BBFB ObjectCheckSlanting
 * WHAT IT DOES: Takes as much of a slanting step as the ground allows.
 * HOW: Both parts together, then only the part across, then only the one up or
 * down. What cannot be taken is set to 0.
 * WAITS: no.
 * Entry: the steps in $1E and $1F. Exit: true if nothing is left of the step.
 */
bool ObjectCheckSlanting(void)
{
    if (!ObjectCheckAcross(true) && !ObjectCheckUpDown(true)) {
        return false;
    }

    u8 down = rd8(work_p);
    wr8(work_p, 0);
    if (!ObjectCheckAcross(true)) {
        return false;
    }
    wr8(work_p, down);

    wr8(work_o, 0);
    if (!ObjectCheckUpDown(true)) {
        return false;
    }
    wr8(work_o, 0);
    wr8(work_p, 0);
    return true;
}

/*
 * @routine C1:BC2C ObjectCheckBothUnused
 * WHAT IT DOES: Tries the step across and then the one up or down, without sliding.
 * HOW: The second only if the first is not stopped. Nothing calls it; the original
 * leaves the answer in the carry.
 * WAITS: no.
 * Entry: the steps in $1E and $1F. Exit: nothing.
 */
void ObjectCheckBothUnused(void)
{
    if (!ObjectCheckAcross(true)) {
        (void)ObjectCheckUpDown(true);
    }
}

/* Stopped, and this is why. */
static bool stopped_by(u8 stop)
{
    wr8(scratch_c, stop);
    return true;
}

/* The same, but a corner seen before goes first. */
static bool stopped_unless_corner(u8 stop)
{
    if (rd8(scratch_c) < CORNER_SAME_SIGN) {
        wr8(scratch_c, stop);
    }
    return true;
}

/* How far from the start of the cell the object ends: below 0 it reaches into the next. */
static u8 far_end(u32 point)
{
    u8 at = rd8(point);
    return (u8)(at - rd8(scratch_d));
}

static bool below_0(u8 n)
{
    return n & 0x80;
}

/*
 * @routine C1:BC37 ObjectProbeLeftwards
 * WHAT IT DOES: Tells if the ground along the upper or lower side of an object is closed.
 * HOW: Goes from its right end cell by cell to the left, as far as it is wide. A
 * wall under only its right or left 8 dots, while it goes straight up or down, is
 * a corner it can slip round. In a tile with a slanting edge the ends of the
 * object are held against the diagonal; a tile that is solid at the side the
 * object comes from stops it at once. Going straight, a dot or two in the very
 * tip of the solid half do not count.
 * WAITS: no.
 * Entry: the right end in $04, $05 and $08 with its tile in $06, $07; the steps.
 * Exit: true if it is closed, and why in $02.
 */
bool ObjectProbeLeftwards(void)
{
    wr8(scratch_d, rd8(work_k));
    wr8(scratch_c, 0);
    bool up = rd8(work_p) & BACKWARD;
    bool straight = rd8(work_o) == 0;
    u8 x = rd8(scratch_e);
    u8 y = rd8(scratch_f);
    u8 left = far_end(scratch_e);

    if (cell_is_wall()) {
        if (!straight || x >= 8) {
            return true;
        }
        wr8(scratch_c, up ? CORNER_SAME_SIGN : CORNER_OTHER_SIGN);
    } else {
        switch (rd8(scratch_g) & 7) {
        case 0:
            if (!below_0(left)) {
                return false;
            }
            break;
        case SOLID_LOWER_LEFT:
            if (x <= y || below_0(left) || left <= y) {
                return stopped_by(SOLID_LOWER_LEFT);
            }
            return false;
        case SOLID_UPPER_RIGHT:
            if (!up && straight && x < 2) {
                return false;
            }
            if (x >= y) {
                return stopped_by(SOLID_UPPER_RIGHT);
            }
            if (!below_0(left)) {
                return false;
            }
            break;
        case SOLID_UPPER_LEFT:
            if ((x ^ 0x0F) >= y || below_0(left) || (left ^ 0x0F) >= y) {
                return stopped_by(SOLID_UPPER_LEFT);
            }
            return false;
        case SOLID_LOWER_RIGHT:
            if (up && straight && x < 2) {
                return false;
            }
            if ((x ^ 0x0F) <= y) {
                return stopped_by(SOLID_LOWER_RIGHT);
            }
            if (!below_0(left)) {
                return false;
            }
            break;
        default:
            return false;
        }
    }

    /* On to the cells further left, till one has something in it. */
    u8 rest = (u8)-left;
    for (;;) {
        wr8(scratch_d, rest);
        wr8(scratch_e, 0x0F);
        u8 column = (u8)((rd8(scratch_i) & 0x7F) - 1);
        if (below_0(column)) {
            column = (u8)(rd8(layer_1_tiles_x) - 1);
        }
        if (rd8(scratch_i) & 0x80) {
            column |= 0x80;
        }
        wr8(scratch_i, column);
        read_cell(rd16(scratch_i));
        if (cell_is_wall()) {
            left = far_end(scratch_e);
            if (!straight || rd8(scratch_c) != 0 || below_0(left) || left < 8) {
                return stopped_by(0);
            }
            return stopped_by(up ? CORNER_OTHER_SIGN : CORNER_SAME_SIGN);
        }
        if ((rd8(scratch_g) & 7) != 0) {
            break;
        }
        rest = (u8)(rd8(scratch_d) - 0x10);
        if (below_0(rest)) {
            return rd8(scratch_c) != 0;
        }
    }

    u8 edge = rd8(scratch_g) & 7;
    switch (edge) {
    case SOLID_LOWER_LEFT:
    case SOLID_UPPER_LEFT:
        left = far_end(scratch_e);
        if (below_0(left)) {
            return stopped_by(edge);
        }
        wr8(scratch_e, left);
        if (up && straight && left >= 0x0E) {
            return false;
        }
        if (edge == SOLID_LOWER_LEFT ? left <= y : (left ^ 0x0F) >= y) {
            return stopped_by(edge);
        }
        return false;
    case SOLID_UPPER_RIGHT:
    case SOLID_LOWER_RIGHT:
        return stopped_unless_corner(edge);
    default:
        return false;
    }
}

/*
 * @routine C1:BE15 ObjectProbeUpwards
 * WHAT IT DOES: Tells if the ground along the left or right side of an object is closed.
 * HOW: As ObjectProbeLeftwards, from the lower end 8 dots up, which reaches into
 * one more cell at the most. Going straight, up to four dots in the tip of a solid
 * half do not count.
 * WAITS: no.
 * Entry: the lower end in $04, $05 and $08 with its tile in $06, $07; the steps.
 * Exit: true if it is closed, and why in $02.
 */
bool ObjectProbeUpwards(void)
{
    wr8(scratch_d, BASE_HEIGHT);
    wr8(scratch_c, 0);
    bool to_left = rd8(work_o) & BACKWARD;
    bool straight = rd8(work_p) == 0;
    u8 x = rd8(scratch_e);
    u8 y = rd8(scratch_f);
    u8 top = far_end(scratch_f);

    if (cell_is_wall()) {
        if (!straight || y >= 8) {
            return true;
        }
        wr8(scratch_c, to_left ? CORNER_SAME_SIGN : CORNER_OTHER_SIGN);
        if (!below_0(top)) {
            return true;
        }
    } else {
        switch (rd8(scratch_g) & 7) {
        case 0:
            if (!below_0(top)) {
                return false;
            }
            break;
        case SOLID_LOWER_LEFT:
            if (!to_left && straight && y < 4) {
                return false;
            }
            if (y >= x) {
                return stopped_by(SOLID_LOWER_LEFT);
            }
            if (!below_0(top)) {
                return false;
            }
            break;
        case SOLID_UPPER_RIGHT:
            if (y <= x || below_0(top) || top <= x) {
                return stopped_by(SOLID_UPPER_RIGHT);
            }
            return false;
        case SOLID_UPPER_LEFT:
            if ((x ^ 0x0F) >= y || below_0(top) || (top ^ 0x0F) >= x) {
                return stopped_by(SOLID_UPPER_LEFT);
            }
            return false;
        case SOLID_LOWER_RIGHT:
            if (to_left && straight && y < 4) {
                return false;
            }
            if ((x ^ 0x0F) <= y) {
                return stopped_by(SOLID_LOWER_RIGHT);
            }
            if (!below_0(top)) {
                return false;
            }
            break;
        default:
            return false;
        }
    }

    /* On to the cell above. */
    wr8(scratch_d, (u8)-top);
    wr8(scratch_f, 0x0F);
    u8 row = rd8(scratch_i + 1);
    u8 low = rd8(scratch_i);
    wr8(scratch_i, (u8)(low << 1));
    row = (u8)(((row << 1 | low >> 7) & 0x7F) - 1);
    if (below_0(row)) {
        row = (u8)(rd8(layer_1_tiles_y) - 1);
    }
    wr8(scratch_i + 1, row >> 1);
    wr8(scratch_i, (u8)(rd8(scratch_i) >> 1 | row << 7));
    read_cell(rd16(scratch_i));
    top = far_end(scratch_f);

    if (cell_is_wall()) {
        if (!straight || rd8(scratch_c) != 0 || top < 8) {
            return stopped_by(0);
        }
        return stopped_by(to_left ? CORNER_OTHER_SIGN : CORNER_SAME_SIGN);
    }
    u8 edge = rd8(scratch_g) & 7;
    switch (edge) {
    case 0:
        return rd8(scratch_c) != 0;
    case SOLID_UPPER_RIGHT:
        if (to_left && straight && rd8(scratch_f) >= 0x0C) {
            return false;
        }
        return top <= x ? stopped_by(edge) : false;
    case SOLID_UPPER_LEFT:
        if (!to_left && straight && rd8(scratch_f) >= 0x0C) {
            return false;
        }
        return (top ^ 0x0F) >= x ? stopped_by(edge) : false;
    case SOLID_LOWER_LEFT:
    case SOLID_LOWER_RIGHT:
        return stopped_unless_corner(edge);
    default:
        return false;
    }
}
