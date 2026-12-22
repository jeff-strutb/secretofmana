/* The flight: the far hills and the sky above the ground, which move past as the flyer turns. */
#include "engine/flight_horizon.h"

#include <string.h>

#include "data/data.h"
#include "system/state.h"
#include "video/video.h"

enum { COLUMN_TILES = 16, SCREEN_COLUMNS = 32, MAP_COLUMNS = 128, MAP_ROWS = 64, TILE_DOTS = 8 };

/* The two layers above the horizon turn at different speeds, each with a picture that comes round after its columns. */
typedef struct HorizonLayer {
    TileMap map;
    DataSet picture;
    int columns;
    s32 scroll;                 /* across, in 256ths of a dot */
    int shown;                  /* the scroll when a column was put in last, in dots, a multiple of 8 */
    int column;                 /* the picture's column at the left edge */
} HorizonLayer;

static KEEP HorizonLayer near_layer = { .map = MAP_FLIGHT_1, .picture = SET_FLIGHT_HORIZON_NEAR, .columns = 224 };
static KEEP HorizonLayer far_layer = { .map = MAP_FLIGHT_2, .picture = SET_FLIGHT_HORIZON_FAR, .columns = 160 };

/* A column of the picture goes into the map. */
static void put_column(const HorizonLayer *layer, int x, int column)
{
    u16 tiles[COLUMN_TILES];

    memcpy(tiles, data_at(layer->picture, (u16)(column * sizeof tiles)), sizeof tiles);
    video_map(layer->map, x, 0, 1, COLUMN_TILES, tiles);
}

/* Moves a layer and, if a new column of tiles comes into sight, puts it into the map. */
static void turn_layer(HorizonLayer *layer, bool right, int step)
{
    layer->scroll += right ? step : -step;
    int shown = layer->scroll >> 8 & 0x3F8;     /* the map comes round after 1024 dots */
    if (shown == layer->shown)
        return;
    layer->shown = shown;

    int x = shown / 8;
    int column;
    if (right) {
        layer->column = (layer->column + 1) % layer->columns;
        column = (layer->column + SCREEN_COLUMNS) % layer->columns;
        x = (x + SCREEN_COLUMNS) % MAP_COLUMNS;
    } else {
        layer->column = (layer->column + layer->columns - 1) % layer->columns;
        column = layer->column;
    }

    put_column(layer, x, column);
}

/* A view larger than the screen shows more columns on both sides, and above the picture its highest row again. */
static void fill_view(const HorizonLayer *layer)
{
    int beside = view.x / TILE_DOTS + 2;
    int above = view.y == 0 ? 0 : view.y / TILE_DOTS + 1;

    for (int i = -beside; i <= SCREEN_COLUMNS + beside; i++) {
        int column = (layer->column + i + layer->columns) % layer->columns;
        int x = (layer->shown / TILE_DOTS + i + MAP_COLUMNS) % MAP_COLUMNS;
        u16 highest[VIEW_Y_MOST / TILE_DOTS + 1];

        put_column(layer, x, column);
        if (above == 0)
            continue;
        memcpy(highest, data_at(layer->picture, (u16)(column * COLUMN_TILES * sizeof *highest)), sizeof *highest);
        for (int row = 1; row < above; row++)
            highest[row] = highest[0];
        video_map(layer->map, x, MAP_ROWS - above, 1, above, highest);
    }
}

/*
 * @routine C0:8455 FlightTurnHorizon
 * WHAT IT DOES: Moves the two layers above the horizon by one frame's turn.
 * HOW: The near one goes by 7 dots, the far one by 5, or half of that for a slow turn. Every 8 dots a new column of
 * 16 tiles is needed at the edge that comes into sight: at the left one, or 32 columns further.
 */
void FlightTurnHorizon(bool right, int steps)
{
    int part = steps == 4 ? 256 : 128;

    turn_layer(&near_layer, right, 7 * part);
    turn_layer(&far_layer, right, 5 * part);
}

/* What the heading lacks to a full circle, times the width of the picture, gives its column. */
static void place_layer(HorizonLayer *layer, int lacks)
{
    layer->scroll = 0;
    layer->shown = 0;
    layer->column = lacks * layer->columns >> 8;
}

/*
 * @routine C0:8566 FlightPlaceHorizon
 * WHAT IT DOES: Finds the columns of the two layers above the horizon for the heading.
 */
void FlightPlaceHorizon(void)
{
    g.flight_heading &= 0x3FC;
    int lacks = (0x3FF - g.flight_heading) >> 2;
    place_layer(&near_layer, lacks);
    place_layer(&far_layer, lacks);
}

void FlightHorizonShow(void)
{
    if (view_is_larger()) {
        fill_view(&near_layer);
        fill_view(&far_layer);
    }
    picture.scroll[0].x = (s16)(near_layer.scroll >> 8);
    picture.scroll[1].x = (s16)(far_layer.scroll >> 8);
}
