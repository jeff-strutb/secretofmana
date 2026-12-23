/* Loading what a flight shows: the ground, the creature, the colours and the horizon. */
#include "engine/flight_load.h"

#include <string.h>

#include "data/data.h"
#include "engine/flight.h"
#include "engine/flight_shows.h"
#include "plus/world.h"
#include "system/state.h"
#include "video/video.h"

enum { GROUND_TILES = 256, TILE_DOTS = 64, CREATURE_TILES = 128, HORIZON_TILES = 128 };
enum { ROWS = 15, ROW_COLOURS = 15, PALETTE = 16, HALF_THE_COLOURS = 128, ALL_COLOURS = 256 };
enum { GROUND_TILES_HIDDEN = 240 };     /* the 16 tiles that can take the place of the shown ones */

/* The dots of the ground's tiles, a byte each: the row of colours of the tile in the high half. */
static const u8 *ground_dots(int tile)
{
    return data_at(SET_FLIGHT_GROUND, (u16)(tile * TILE_DOTS));
}

/* Is this the flight in which the heroes are thrown through the air? */
static bool heroes_alone(void)
{
    return g.flight_by_itself && !(g.flight_kind & FLIGHT_WITH_CREATURE);
}

/*
 * @routine C1:FAAF FlightSettleLastTile
 * WHAT IT DOES: Puts the last tile of the two kept groups of ground right for the kind of flight.
 */
static void settle_last_tile(void)
{
    enum { LAST = 15 * TILE_DOTS };
    u8 *shown = &g.flight_ground_shown[LAST];
    u8 *hidden = &g.flight_ground_hidden[LAST];

    if (g.flight_kind == FLIGHT_LAND_UP || g.flight_kind == FLIGHT_HOVERING) {
        memcpy(shown, hidden, TILE_DOTS);
    } else if (g.flight_kind == FLIGHT_CIRCLES_FIRST) {
        memcpy(hidden, shown, TILE_DOTS);
    } else if (g.flight_kind == (FLIGHT_LAND_UP | FLIGHT_CIRCLES_SECOND)) {
        u8 other[TILE_DOTS];
        memcpy(other, shown, TILE_DOTS);
        memcpy(shown, hidden, TILE_DOTS);
        memcpy(hidden, other, TILE_DOTS);
    }
}

/*
 * @routine C1:FA10 FlightKeepGroundPictures
 * WHAT IT DOES: Keeps the tiles of the ground that change during a flight: the moving pictures, and the sunken land
 * and what lies over it, which are the other way round while the land is up.
 */
static void keep_ground_pictures(void)
{
    bool up = g.flight_kind & FLIGHT_LAND_UP;

    memcpy(g.flight_moving_pictures, plus_moving_ground(ground_dots(GROUND_TILES_MOVING)), sizeof g.flight_moving_pictures);
    memcpy(g.flight_ground_hidden, ground_dots(up ? GROUND_TILES_SHOWN : GROUND_TILES_HIDDEN), sizeof g.flight_ground_hidden);
    memcpy(g.flight_ground_shown, ground_dots(up ? GROUND_TILES_HIDDEN : GROUND_TILES_SHOWN), sizeof g.flight_ground_shown);
    settle_last_tile();
    video_ground_tiles(TILES_GROUND, GROUND_TILES_SHOWN, g.flight_ground_shown, (int)sizeof g.flight_ground_shown / TILE_DOTS);
}

/*
 * @routine C1:F83C FlightLoadGround
 * WHAT IT DOES: Loads the 256 tiles of the ground seen from the air.
 * HOW: The original spread the tiles' rows of colours out in the palette first. FlightLoadColours writes over that but
 * for the first colour of each row, and one of these is seen: dots of four of the tiles have colour 64.
 */
static void load_ground(void)
{
    enum { ROW_TILES = 32 };            /* two bytes of rows to a colour */

    video_ground_tiles(TILES_GROUND, 0, ground_dots(0), GROUND_TILES);
    for (int row = 1; row < HALF_THE_COLOURS / PALETTE; row++) {
        int low = *ground_dots(row * ROW_TILES) & 0xF0;
        int high = *ground_dots(row * ROW_TILES + 1) & 0xF0;
        g.screen_palettes[row * PALETTE] = (u16)(high << 8 | low);
    }
    keep_ground_pictures();
}

/*
 * @routine C1:F8A7 FlightLoadFlyer
 * WHAT IT DOES: Loads the sprite tiles of the creature that carries the heroes, or of the heroes alone.
 */
static void load_flyer(void)
{
    if (heroes_alone())
        FlightLoadHeroes();
    else
        video_tiles(TILES_SPRITES, 0, data_at(SET_FLIGHT_CREATURE, 0), CREATURE_TILES);
}

/*
 * @routine C1:F8E5 FlightLoadColoursFar
 * @routine C1:F8E9 FlightLoadColours
 * WHAT IT DOES: Loads the colours of a flight: 15 rows of 15. For the heroes alone their own colours follow.
 */
void FlightLoadColours(void)
{
    enum { NO_RED = 0xFFE0, SET_BYTES = ROWS * ROW_COLOURS * sizeof(u16) };
    const u8 *colours = data_at(SET_FLIGHT_PALETTES, g.flight_kind & FLIGHT_HOVERING ? SET_BYTES : 0);

    g.screen_palettes[0] = 0;
    g.map_colours[0] = 0;
    for (int row = 0; row < ROWS; row++) {
        for (int i = 1; i <= ROW_COLOURS; i++) {
            int at = row * PALETTE + i;
            u16 colour = data_u16(colours);
            colours += sizeof(u16);
            if (at < HALF_THE_COLOURS)
                g.screen_palettes[at] = colour;
            else
                g.sprite_palettes[at - HALF_THE_COLOURS] = colour;
            g.map_colours[at] = colour & NO_RED;
        }
    }

    /* the flashing goes by these bits */
    g.frame_counter &= 0xFE3F;
    if (heroes_alone())
        FlightLoadHeroColours();
}

/*
 * @routine C1:F96A FlightLoadHorizon
 * WHAT IT DOES: Empties the maps of the two horizon layers and loads their tiles.
 */
static void load_horizon(void)
{
    video_map_fill(MAP_FLIGHT_1, 0);
    video_map_fill(MAP_FLIGHT_2, 0);
    video_tiles(TILES_FLIGHT, 0, data_at(SET_FLIGHT_HORIZON_TILES, 0), HORIZON_TILES);
}

/*
 * @routine C1:F828 FlightLoadPictures
 * WHAT IT DOES: Loads all pictures and colours of a flight.
 */
void FlightLoadPictures(void)
{
    load_ground();
    load_flyer();
    FlightLoadColours();
    FlightHoverLoad();
    video_colours(0, HALF_THE_COLOURS, g.screen_palettes);
    video_colours(HALF_THE_COLOURS, ALL_COLOURS - HALF_THE_COLOURS, g.sprite_palettes);
    load_horizon();
}
