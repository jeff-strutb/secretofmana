/* The flight: the map of the world, brought row by row and column by column to the ground's picture. */
#include "engine/flight_map.h"

#include <string.h>

#include "data/data.h"
#include "engine/flight_horizon.h"
#include "plus/world.h"
#include "system/state.h"
#include "video/video.h"

enum { FIELD_DOTS = 8, HALF_THE_GROUND = GROUND_FIELDS / 2 };

/* The rows of the world the flight has fetched, row n in place n modulo 128. The original's store, which it needs: a
   column of the ground comes from these rows, also where they are still those of an older place. */
static KEEP u8 fetched[GROUND_FIELDS][WORLD_FIELDS];

/*
 * @routine C0:9985 MapWorldCopyUnpacker
 * @routine C0:99F3 MapWorldUnpackRow
 * @routine C0:9A06 MapWorldUnpackRowTo
 * @routine C0:9A60 MapWorldUnpackFields
 * WHAT IT DOES: Gives one row of the world. The converter has unpacked them all.
 */
const u8 *WorldRow(int row, u8 room[WORLD_FIELDS])
{
    row &= WORLD_FIELDS - 1;
    return plus_world_row(row, data_item(SET_WORLD_FIELDS, (u32)row, WORLD_FIELDS), room);
}

/* The field at the edge of the ground's picture round a place, ahead of it or behind. */
static int edge_field(u16 place, FieldEdge edge)
{
    int field = place / FIELD_DOTS;
    return (edge == EDGE_AHEAD ? field + HALF_THE_GROUND - 1 : field - HALF_THE_GROUND) & (WORLD_FIELDS - 1);
}

/*
 * @routine C0:98E4 FlightMapFetchRow
 * @routine C0:9881 FlightMapSendRow
 * WHAT IT DOES: Puts the row of the world that comes into the ground's picture there.
 * HOW: The 128 fields start somewhere inside the picture's row and go on at its beginning, and the world's row comes
 * round too.
 */
static void fetch_row(void)
{
    int row = edge_field(g.world_y, g.flight_row_wanted);
    int first = edge_field(g.world_x, EDGE_BEHIND);
    int y = row % GROUND_FIELDS;
    u8 fields[GROUND_FIELDS], room[WORLD_FIELDS];

    memcpy(fetched[y], WorldRow(row, room), WORLD_FIELDS);
    for (int i = 0; i < GROUND_FIELDS; i++) {
        int column = (first + i) % WORLD_FIELDS;
        fields[column % GROUND_FIELDS] = fetched[y][column];
    }
    video_map_tiles(MAP_GROUND, 0, y, GROUND_FIELDS, 1, fields);
    g.flight_row_wanted = NO_EDGE;
}

/*
 * @routine C0:993C FlightMapFetchColumn
 * @routine C0:984D FlightMapSendColumn
 * WHAT IT DOES: Puts the column of the world that comes into the ground's picture there, from the rows fetched.
 */
static void fetch_column(void)
{
    int column = edge_field(g.world_x, g.flight_column_wanted);
    u8 fields[GROUND_FIELDS];

    for (int y = 0; y < GROUND_FIELDS; y++)
        fields[y] = fetched[y][column];
    video_map_tiles(MAP_GROUND, column % GROUND_FIELDS, 0, 1, GROUND_FIELDS, fields);
    g.flight_column_wanted = NO_EDGE;
}

/* Whether a row or a column of the world lies in the ground's picture round a place. */
static bool in_picture(int line, u16 place)
{
    return ((line - edge_field(place, EDGE_BEHIND)) & (WORLD_FIELDS - 1)) < GROUND_FIELDS;
}

/* Turns the great tree of a "New Game +" to the side it is seen from. */
static void turn_tree(void)
{
    static KEEP int shown;
    const int look = plus_tree_look();

    if (look == shown)
        return;
    shown = look;
    for (int row = TREE_FIRST_ROW; look >= 0 && row < TREE_FIRST_ROW + TREE_FIELDS; row++) {
        u8 room[WORLD_FIELDS];

        if (!in_picture(row, g.world_y))
            continue;
        memcpy(fetched[row % GROUND_FIELDS], WorldRow(row, room), WORLD_FIELDS);
        for (int column = TREE_FIRST_COLUMN; column < TREE_FIRST_COLUMN + TREE_FIELDS; column++)
            if (in_picture(column, g.world_x))
                video_map_tiles(MAP_GROUND, column % GROUND_FIELDS, row % GROUND_FIELDS, 1, 1, &fetched[row % GROUND_FIELDS][column]);
    }
}

/*
 * @routine C0:983A FlightMapFetch
 * @routine C0:9840 FlightMapSend
 * WHAT IT DOES: Brings the row and the column of the ground that the flight has come in reach of.
 * HOW: The row first, as the column is taken from the rows already there.
 */
void FlightMapFetch(void)
{
    if (g.flight_row_wanted != NO_EDGE)
        fetch_row();
    if (g.flight_column_wanted != NO_EDGE)
        fetch_column();
    turn_tree();
}

/*
 * @routine C0:9996 FlightMapFillPicture
 * WHAT IT DOES: Fills the whole ground picture and the layers above the horizon at the start of a flight.
 * HOW: Moves the place down by a field 128 times and brings the row before it each time. Then turns the heading back
 * by a quarter of the circle and forward again in 64 steps, with a column of the two layers at each.
 */
void FlightMapFillPicture(void)
{
    enum { QUARTER = 0x100, STEPS = 64, STEP = QUARTER / STEPS, CIRCLE = 0x3FF };
    u16 place = g.world_y;

    for (int i = 0; i < GROUND_FIELDS; i++) {
        g.flight_row_wanted = EDGE_BEHIND;
        fetch_row();
        g.world_y += FIELD_DOTS;
    }
    g.world_y = place;

    g.flight_heading = (g.flight_heading - QUARTER) & CIRCLE;
    for (int i = 0; i < STEPS; i++) {
        g.flight_heading = (g.flight_heading + STEP) & CIRCLE;
        FlightTurnHorizon(false, 4);
    }
}

u8 FlightFieldAt(u16 x, u16 y)
{
    return fetched[y / FIELD_DOTS % GROUND_FIELDS][x / FIELD_DOTS % WORLD_FIELDS];
}
