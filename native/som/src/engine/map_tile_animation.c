/* The moving tiles of a map: setting them up, choosing the frame each one shows, and showing it. */
#include <string.h>

#include "engine/map_parts.h"
#include "engine/map_tiles.h"
#include "video/video.h"

enum { TILE = 32, HALF_TILE = 16, PAIR = 2 * TILE };

static KEEP int moving_tiles;
static KEEP MovingTile moving[MOVING_TILES];

/*
 * @routine C1:B1D0 MapTileSetUp
 * WHAT IT DOES: Fills the record of one moving tile and makes all its frames.
 * HOW: It takes a step every 2, 4, 6 or 8 frames; the first one comes earlier for some tiles, by their number in the list, so that not all
 * move at once.
 */
static void set_up(MovingTile *tile, const MovingTileEntry *entry, int number)
{
    static const u8 first_step_mask[4] = { 1, 3, 3, 7 };

    tile->kind = entry->kind;
    tile->tile = entry->tile;
    tile->pace = (u8)(entry->pace * 2 + 1);
    tile->timer = (u8)(number & first_step_mask[entry->pace]);
    tile->at = 0;
    memcpy(tile->frames, MapTileDots(tile->tile), PAIR);
    MapTileMakeFrames(tile);
}

/*
 * @routine C1:B17E MapTilesSetUp
 * WHAT IT DOES: Sets up the moving tiles of a map that is being loaded.
 * HOW: Bit 6 of the header's byte says that there are moving tiles, the low six bits which set. No more than 16 are taken.
 */
void MapTilesSetUp(u8 tiles)
{
    enum { HAS_MOVING_TILES = 0x40, SET = 0x3F };

    moving_tiles = 0;
    if (!(tiles & HAS_MOVING_TILES))
        return;
    const MovingTileEntry *entry = (const MovingTileEntry *)data_at(SET_MOVING_TILE_LISTS, data.moving_tile_sets[tiles & SET]);
    for (; entry->kind != MAP_LIST_END && moving_tiles < MOVING_TILES; entry++, moving_tiles++)
        set_up(&moving[moving_tiles], entry, moving_tiles);
}

/* Shows the next whole frame, of one tile or of a pair. */
static void show_frame(MovingTile *tile, int tiles, int frames)
{
    int size = tiles * TILE;

    tile->at = (u16)((tile->at + size) % (frames * size));
    video_tiles(TILES_MAP, tile->tile, &tile->frames[tile->at], tiles);
}

/* Shows the next of the eight rows of a frame, and after the last the first of the next frame. The second tile of a pair is the one whose
   number differs in the lowest bit: for a pair that begins with an odd number that is the tile before it, not behind it. */
static void show_row(MovingTile *tile, int tiles, int frames)
{
    enum { ROWS = 8 };
    int size = tiles * TILE;
    int row = tile->at % size / 2 + 1;
    int frame = tile->at / size;

    if (row == ROWS) {
        row = 0;
        frame = (frame + 1) % frames;
    }
    tile->at = (u16)(frame * size + row * 2);
    for (int i = 0; i < tiles; i++) {
        const u8 *dots = &tile->frames[tile->at + i * TILE];
        video_tile_rows(TILES_MAP, tile->tile ^ i, row, dots, 1);
        video_tile_rows(TILES_MAP, tile->tile ^ i, row + ROWS, dots + HALF_TILE, 1);
    }
}

/*
 * @routine C1:C026 MapTileNextFrame
 * WHAT IT DOES: Moves one moving tile on and shows what has changed.
 * HOW: The kind says how. Most show a whole new frame each time; the kinds 2, 3, 10, 11 and 13 one row, so that the new frame comes in from
 * top to bottom.
 */
static void next_frame(MovingTile *tile)
{
    switch (tile->kind) {
    case 0: case 1: case 6: case 7:
        show_frame(tile, 1, 16);
        break;
    case 2: case 3:
        show_row(tile, 1, 8);
        break;
    case 8: case 9:
        show_frame(tile, 2, 32);
        break;
    case 10: case 11:
        show_row(tile, 2, 16);
        break;
    case 12:
        show_frame(tile, 2, 4);
        break;
    case 13:
        show_row(tile, 2, 2);
        break;
    default:
        show_frame(tile, 2, 16);
        break;
    }
}

/*
 * @routine C1:BFE0 MapAnimateTiles
 * WHAT IT DOES: Gives every moving tile of the map its next frame when its time is up.
 */
void MapAnimateTiles(void)
{
    for (int i = 0; i < moving_tiles; i++) {
        if (moving[i].timer != 0) {
            moving[i].timer--;
            continue;
        }
        moving[i].timer = moving[i].pace;
        next_frame(&moving[i]);
    }
}
