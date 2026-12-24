/* world.c: see world.h. */
#include "plus/world.h"

#include <string.h>

#include "data/data.h"
#include "engine/flight_ground.h"
#include "engine/flight_load.h"
#include "engine/flight_parts.h"
#include "engine/world_maps.h"
#include "plus/art.h"

bool plus_world(void)
{
    return plus(PLUS_ENHANCED_WORLD_MAP);
}

/* ---- what the story changes ---- */

enum { FORTRESS = 0x41, TREE = 0x46, TROPICS = 0x27, WATER_OF_THE_DESERT = 0x29 };      /* event flags */

static bool fortress_rises(void) { return g.event_flags[FORTRESS] >= 3; }

static bool tree_stands(void)
{
    enum { FALLEN = 8 };

    return fortress_rises() && g.event_flags[TREE] < FALLEN;
}

/* Puts what a pack has for this row over it. */
static void put_fields(const char *pack, int row, u8 *fields)
{
    for (const ArtRun *run = plus_next_run(pack, NULL); run != NULL; run = plus_next_run(pack, run))
        if ((int)(run->at / WORLD_FIELDS) == row)
            memcpy(fields + run->at % WORLD_FIELDS, run + 1, run->bytes);
}

const u8 *plus_world_row(int row, const u8 *fields, u8 room[WORLD_FIELDS])
{
    if (!plus_world())
        return fields;
    memcpy(room, fields, WORLD_FIELDS);
    if (fortress_rises())
        put_fields("WORLD_PURE_LAND", row, room);
    if (tree_stands())
        put_fields("WORLD_MANA_TREE", row, room);
    if (g.event_flags[TROPICS] >= 3)
        put_fields("WORLD_TROPICS", row, room);
    if (g.event_flags[WATER_OF_THE_DESERT] < 2)
        put_fields("WORLD_DRY_DESERT", row, room);
    return room;
}

/* ---- the ground that moves ---- */

enum { TILE_DOTS = 64, PICTURES = 64, ROW = 16 };

const u8 *plus_moving_ground(const u8 *usual)
{
    return plus_world() ? plus_art_moving_ground() : usual;
}

/* Shows a tile as another picture than its own: `later` pictures behind the one the usual tile has now. */
static void show(int tile, int later)
{
    video_ground_tiles(TILES_GROUND, tile, &g.flight_moving_pictures[(flight.moving_picture * 2 + later) % PICTURES * TILE_DOTS], 1);
}

/*
 * The first of a pair of the sea and of the ice are there three times more, each a quarter of their movement later, so that waves run
 * over the sea. Two others have a second one that is half of it later.
 */
void plus_move_ground(void)
{
    enum { PAIRS = 8, SEA = 0, CHIMNEY = 3, ICE = 4, FROST = 5, QUARTERS = 4 };
    const int pair = flight.moving_picture % PAIRS, tile = GROUND_TILES_MOVING + pair * 2;

    if (!plus_world())
        return;
    if (pair == SEA || pair == ICE) {
        for (int quarter = 1; quarter < QUARTERS; quarter++)
            show(tile + quarter * ROW, quarter * ROW);
    } else if (pair == CHIMNEY) {
        show(tile + 1 + 2 * ROW, 1 + 2 * ROW);
    } else if (pair == FROST) {
        show(tile + 2 * ROW, 2 * ROW);
    }
}
