/* Loading a map's tiles and colours, and the small tiles every map shares. */
#include <string.h>

#include "engine/map_parts.h"
#include "video/video.h"

enum { TILE = 32, HALF_TILE = 16, ROWS = 8 };           /* bytes of a tile of 16 colours; two of its four planes, which is a tile of 4 colours */
enum { SET_TILES = 864, PICTURES = 8, PICTURE_TILES = 4, ALL_TILES = SET_TILES + PICTURES * PICTURE_TILES };

/* The map's tiles as they were loaded: the frames of the moving ones are made from them. */
static KEEP u8 map_tiles[ALL_TILES][TILE];

const u8 *MapTileDots(int tile)
{
    return map_tiles[tile];
}

/*
 * @routine C1:F456 MapLoadTileRun
 * WHAT IT DOES: Puts one run of tiles into the map's, whatever way they are kept.
 * HOW: Of some tiles only the first two planes are kept, 16 bytes, or three, 24 bytes; what is not is all ones or all zeros, as
 * the run says.
 */
static int load_run(const TileRun *run, int to)
{
    for (int i = 0; i < run->count; i++, to++) {
        u8 *tile = map_tiles[to];
        u32 number = (u32)(run->first + i);

        if (run->kind == TILES_WHOLE) {
            memcpy(tile, data_item(SET_MAP_TILES_WHOLE, number, TILE), TILE);
            continue;
        }
        bool three = run->kind == TILES_THREE_PLANES;
        const u8 *kept = three ? data_item(SET_MAP_TILES_THREE, number, HALF_TILE + ROWS) : data_item(SET_MAP_TILES_TWO, number, HALF_TILE);
        memcpy(tile, kept, HALF_TILE);
        for (int row = 0; row < ROWS; row++) {
            tile[HALF_TILE + 2 * row] = three ? kept[HALF_TILE + row] : run->third;
            tile[HALF_TILE + 2 * row + 1] = run->fourth;
        }
    }
    return to;
}

/*
 * @routine C1:F413 MapLoadTileSet
 * WHAT IT DOES: Puts the map's set of tiles together from its runs, which follow each other.
 */
static void load_tile_set(int set)
{
    const TileRun *run = (const TileRun *)data_at(SET_TILE_RUNS, data.tile_sets[set]);

    for (int to = 0; run->count != 0; run++)
        to = load_run(run, to);
}

/*
 * @routine C1:F5CE MapLoadMovingTiles
 * WHAT IT DOES: Loads the first frame of the map's eight turning pictures, four tiles each.
 * HOW: The set is looked up by the whole byte of the header, with the marks in its top bits. Without marks that is the set of that
 * number, and its pictures stand still on the map. With one it is another place of the list: where the pictures turn, the right ones
 * come with the first turn of each; those a set has none for stay as they are loaded here.
 */
static void load_turning_pictures(u8 tiles)
{
    enum { NUMBER = 0x3F, FIRST = 1024, FRAMES = 4 };
    const u8 *list = &data.map_picture_list[data.map_picture_sets[tiles] * 2];

    for (int i = 0; i < PICTURES; i++) {
        u32 tile = (u32)(FIRST + (list[i] & NUMBER) * FRAMES * PICTURE_TILES);
        memcpy(map_tiles[SET_TILES + i * PICTURE_TILES], data_item(SET_MAP_TILES_WHOLE, tile, TILE), PICTURE_TILES * TILE);
    }
}

/*
 * @routine C1:F62D MapLoadTileColours
 * WHAT IT DOES: Sets up the eight rows of background colours for a map.
 * HOW: The first row is emptied; a set has 15 colours for each of the other seven, whose first ones are left as they are. While the
 * logo is up its colours fill the first row; else, once a door has been used, the two colours of the recharge figures are put
 * into it.
 */
static void load_colours(int set)
{
    enum { ROW = 16, COLOURS = ROW - 1, SET_ROWS = 7, FIGURES = 2 };

    memset(g.screen_palettes, 0, ROW * sizeof g.screen_palettes[0]);
    for (int row = 0; row < SET_ROWS; row++) {
        for (int i = 0; i < COLOURS; i++)
            g.screen_palettes[(row + 1) * ROW + 1 + i] = data.map_colour_sets[set][row][i];
    }
    if (g.map_arrival_kind & ARRIVAL_LOGO) {
        for (int i = 1; i <= COLOURS; i++)
            g.screen_palettes[i] = data.logo_colours[i];
    } else if (g.door_number != 0) {
        g.screen_palettes[FIGURES] = data.recharge_colours[0];
        g.screen_palettes[FIGURES + 1] = data.recharge_colours[1];
    }
}

/*
 * @routine C1:F804 MapShiftShapeLeft
 * @routine C1:F817 MapShiftShapeRight
 * WHAT IT DOES: Copies a tile of 4 colours one dot further left or right.
 * HOW: The dot at the edge it goes away from is doubled, so the shape goes on over the edge.
 */
static void shift_left(u8 *to, const u8 *from)
{
    for (int i = 0; i < HALF_TILE; i++)
        to[i] = (u8)(from[i] << 1 | (from[i] & 0x01));
}

static void shift_right(u8 *to, const u8 *from)
{
    for (int i = 0; i < HALF_TILE; i++)
        to[i] = (u8)(from[i] >> 1 | (from[i] & 0x80));
}

/*
 * @routine C1:F767 MapLoadStatusTiles
 * @routine C1:F7CF MapLoadShiftedShape
 * WHAT IT DOES: Loads the tiles of the text's layer: 8 empty ones, the 48 fixed ones of the status line, and eight small shapes in every
 * place they can have between two tiles.
 * HOW: Of each shape nine tiles are made: one dot further left, as it is, and seven each a dot further right than the last.
 */
static void load_status_tiles(void)
{
    enum { EMPTY = 8, FIXED = 48, SHAPES = 8, SHIFTED = 9 };
    static const u8 empty[EMPTY][HALF_TILE];

    video_tiles(TILES_TEXT, 0, empty, EMPTY);
    video_tiles(TILES_TEXT, EMPTY, data_item(SET_LINE_TILES, 0, HALF_TILE), FIXED);
    for (int shape = 0; shape < SHAPES; shape++) {
        u8 tiles[SHIFTED][HALF_TILE];
        memcpy(tiles[1], data.status_shapes[shape], HALF_TILE);
        shift_left(tiles[0], tiles[1]);
        for (int i = 2; i < SHIFTED; i++)
            shift_right(tiles[i], tiles[i - 1]);
        video_tiles(TILES_TEXT, EMPTY + FIXED + shape * SHIFTED, tiles, SHIFTED);
    }
}

/*
 * @routine C1:F69B MapLoadLineTiles
 * WHAT IT DOES: Empties the maps of the text's layer and loads the tiles it is made of, with the logo's if it is up.
 */
static void load_line_tiles(void)
{
    enum { LOGO_FIRST = 288, LOGO_TILES = 128 };

    video_map_fill(MAP_TEXT, 0);
    video_map_fill(MAP_LOGO, 0);
    load_status_tiles();
    if (g.map_arrival_kind & ARRIVAL_LOGO)
        video_tiles(TILES_TEXT, LOGO_FIRST, data_item(SET_LOGO_TILES, 0, HALF_TILE), LOGO_TILES);
}

/*
 * @routine C1:F702 MapLoadShadows
 * WHAT IT DOES: Loads the ten tiles that the shadows under the objects are made of.
 * HOW: Only the upper halves are kept, in one plane. The lower halves are the same upside down, one row of tiles further down.
 */
static void load_shadows(void)
{
    enum { SHADOWS = 10, ROW_OF_TILES = 16 };

    for (int i = 0; i < SHADOWS; i++) {
        u8 upper[TILE] = { 0 }, lower[TILE] = { 0 };
        for (int row = 0; row < ROWS; row++) {
            upper[2 * row] = data.shadow_tiles[i][row];
            lower[2 * row] = data.shadow_tiles[i][ROWS - 1 - row];
        }
        video_tiles(TILES_SPRITES, i, upper, 1);
        video_tiles(TILES_SPRITES, ROW_OF_TILES + i, lower, 1);
    }
    picture.shadow_tiles = SHADOWS;
}

/*
 * @routine C1:F403 MapLoadTilesAndColours
 * WHAT IT DOES: Loads the colours and all the tiles a map needs.
 */
void MapLoadTilesAndColours(u8 tiles, u8 colours)
{
    enum { TILE_SET = 0x3F, COLOUR_SET = 0x7F };

    load_turning_pictures(tiles);
    load_colours(colours & COLOUR_SET);
    load_line_tiles();
    load_shadows();
    load_tile_set(tiles & TILE_SET);
    video_tiles(TILES_MAP, 0, map_tiles, ALL_TILES);
}
