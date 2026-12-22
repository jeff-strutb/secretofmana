/*
 * map_night.c: the night over the land, in the prologue. It is a picture of 21 by 27 fields in the corner of a large empty map, and a larger view
 * sees past its edges. There it goes on with its own fields: the mountains come again every 7, the clouds with the whole picture, and the rest
 * is grass.
 */
#include "engine/map_night.h"

#include "system/state.h"

enum { NIGHT_MAP = 179 };
enum { ACROSS_ALL = 21 };
enum { CLOUDS = 21, MOUNTAINS = 24, FOOT = 27, GRASS = 28, BELOW = 48, SKY_AGAIN = 90 };  /* the rows on which each begins */

static int round_in(int at, int size) { return (at % size + size) % size; }

static MapField clouds_at(int column, int row)
{
    enum { MOON_ROW = 22, MOON = 6 };

    column = round_in(column, ACROSS_ALL);
    if (row == MOON_ROW && column == MOON)
        column--;                       /* there is one moon */
    return (MapField){ (u8)column, (u8)row };
}

/* The right one of the rivers leaves the picture below. It goes on as the left one does farther up. */
static MapField land_at(int column, int row)
{
    enum { RIVER = 14, RIVER_WIDTH = 6, ROWS_UP = 13, RIVER_ENDS = BELOW + 10, LAST_BEND_ROW = 43 };
    static const MapField grass = { 0, GRASS }, bend = { 14, 42 };

    if (row == LAST_BEND_ROW && column == ACROSS_ALL)
        return bend;
    if (row >= BELOW && row < RIVER_ENDS && column >= RIVER && column < RIVER + RIVER_WIDTH)
        return (MapField){ (u8)(column - RIVER), (u8)(row - ROWS_UP) };
    return grass;
}

bool MapNightField(int column, int row, MapField *shown)
{
    enum { MOUNTAINS_REPEAT = 7, FOOT_PAIR = 18 };
    int width = g.layer_1_tiles_x, height = g.layer_1_tiles_y;

    if (g.map_number != NIGHT_MAP)
        return false;
    column = round_in(column, width);
    row = round_in(row, height);
    *shown = (MapField){ (u8)column, (u8)row };
    if (row < CLOUDS || row >= SKY_AGAIN || (column < ACROSS_ALL && row < BELOW))
        return true;
    if (column >= width / 2)
        column -= width;                /* left of the picture */
    if (row < MOUNTAINS)
        *shown = clouds_at(column, row);
    else if (row < FOOT)
        *shown = (MapField){ (u8)round_in(column, MOUNTAINS_REPEAT), (u8)row };
    else if (row < GRASS)
        *shown = (MapField){ (u8)(FOOT_PAIR + (column & 1)), (u8)row };
    else
        *shown = land_at(column, row);
    return true;
}
