/* The moving tiles of a map: making their frames, each from the one before, moved by a dot or turned over. */
#include <string.h>

#include "engine/map_parts.h"

/*
 * A tile has 32 bytes: eight rows of two bytes for its first two planes, then eight rows for the other two. In each plane a row is a byte,
 * the leftmost dot highest. A frame is one tile, or a pair of them side by side or one above the other.
 */
enum { TILE = 32, HALF_TILE = 16, PAIR = 2 * TILE, ROWS = 8, FRAMES = 16 };

/* Makes a frame from the one before. */
typedef void NextFrame(u8 *to, const u8 *from);

/* Changes one byte of a tile, or the same byte of both tiles of a pair. */
typedef void RowChange(u8 *to, const u8 *from, int at);

static u8 dots_left(u8 row, int by)
{
    return (u8)(row << by | row >> (8 - by));
}

/* ---- rows that go sideways, or are turned over ---- */

static void tile_left(u8 *to, const u8 *from, int at)
{
    to[at] = dots_left(from[at], 1);
}

static void tile_right(u8 *to, const u8 *from, int at)
{
    to[at] = dots_left(from[at], 7);
}

static void pair_left(u8 *to, const u8 *from, int at)
{
    u8 left = from[at], right = from[TILE + at];
    to[at] = (u8)(left << 1 | right >> 7);
    to[TILE + at] = (u8)(right << 1 | left >> 7);
}

static void pair_right(u8 *to, const u8 *from, int at)
{
    u8 left = from[at], right = from[TILE + at];
    to[at] = (u8)(left >> 1 | right << 7);
    to[TILE + at] = (u8)(right >> 1 | left << 7);
}

/*
 * @routine C1:C44F MapTileMirrorBits
 * WHAT IT DOES: Puts the dots of a row in the opposite order.
 */
static u8 mirrored(u8 row)
{
    u8 turned = 0;
    for (int i = 0; i < 8; i++)
        turned = (u8)(turned << 1 | (row >> i & 1));
    return turned;
}

static void pair_mirror(u8 *to, const u8 *from, int at)
{
    u8 left = from[at], right = from[TILE + at];
    to[at] = mirrored(right);
    to[TILE + at] = mirrored(left);
}

/* A new frame with some of the rows changed: every second one, beginning with row `first`, or with `step` 1 all. */
static void change_rows(u8 *to, const u8 *from, int size, int first, int step, RowChange *change)
{
    memcpy(to, from, (size_t)size);
    for (int row = first; row < 2 * ROWS; row += step) {
        change(to, from, 2 * row);
        change(to, from, 2 * row + 1);
    }
}

/*
 * @routine C1:B2F7 MapTileRollLeftFirstBytes
 * @routine C1:B35F MapTileRollLeftLastBytes
 * @routine C1:B32A MapTileRollRightFirstBytes
 * @routine C1:B392 MapTileRollRightLastBytes
 * @routine C1:B3C7 MapTileRollLeft
 * @routine C1:B3E6 MapTileRollRight
 * WHAT IT DOES: The next frame of a tile that rolls to the left or right: its even rows, its odd rows, or all of them a dot further. Where
 * the rows take turns the tile goes half a dot a frame.
 */
static void even_left(u8 *to, const u8 *from) { change_rows(to, from, TILE, 0, 2, tile_left); }
static void odd_left(u8 *to, const u8 *from) { change_rows(to, from, TILE, 1, 2, tile_left); }
static void even_right(u8 *to, const u8 *from) { change_rows(to, from, TILE, 0, 2, tile_right); }
static void odd_right(u8 *to, const u8 *from) { change_rows(to, from, TILE, 1, 2, tile_right); }
static void all_left(u8 *to, const u8 *from) { change_rows(to, from, TILE, 0, 1, tile_left); }
static void all_right(u8 *to, const u8 *from) { change_rows(to, from, TILE, 0, 1, tile_right); }

/*
 * @routine C1:C1EF MapTileEvenRowsLeft
 * @routine C1:C28B MapTileOddRowsLeft
 * @routine C1:C23E MapTileEvenRowsRight
 * @routine C1:C2DA MapTileOddRowsRight
 * @routine C1:C327 MapTileAllRowsLeft
 * @routine C1:C357 MapTileAllRowsRight
 * @routine C1:C386 MapTileEvenRowsMirror
 * @routine C1:C3D3 MapTileOddRowsMirror
 * @routine C1:C420 MapTileAllRowsMirror
 * WHAT IT DOES: The same for a pair of tiles, 16 dots side by side: moved by a dot, or turned over left for right.
 */
static void pair_even_left(u8 *to, const u8 *from) { change_rows(to, from, PAIR, 0, 2, pair_left); }
static void pair_odd_left(u8 *to, const u8 *from) { change_rows(to, from, PAIR, 1, 2, pair_left); }
static void pair_even_right(u8 *to, const u8 *from) { change_rows(to, from, PAIR, 0, 2, pair_right); }
static void pair_odd_right(u8 *to, const u8 *from) { change_rows(to, from, PAIR, 1, 2, pair_right); }
static void pair_all_left(u8 *to, const u8 *from) { change_rows(to, from, PAIR, 0, 1, pair_left); }
static void pair_all_right(u8 *to, const u8 *from) { change_rows(to, from, PAIR, 0, 1, pair_right); }
static void pair_even_mirror(u8 *to, const u8 *from) { change_rows(to, from, PAIR, 0, 2, pair_mirror); }
static void pair_odd_mirror(u8 *to, const u8 *from) { change_rows(to, from, PAIR, 1, 2, pair_mirror); }
static void pair_all_mirror(u8 *to, const u8 *from) { change_rows(to, from, PAIR, 0, 1, pair_mirror); }

/* ---- tiles that go up or down ---- */

/* The dots of `moving` in each row of a tile are taken from the row `by` rows further, round and round; the others stay. */
static void roll_columns(u8 *to, const u8 *from, int by, u8 moving)
{
    for (int half = 0; half < TILE; half += HALF_TILE) {
        for (int row = 0; row < ROWS; row++) {
            int other = (row + by + ROWS) % ROWS;
            for (int plane = 0; plane < 2; plane++) {
                u8 stays = from[half + 2 * row + plane] & (u8)~moving;
                to[half + 2 * row + plane] = stays | (from[half + 2 * other + plane] & moving);
            }
        }
    }
}

/*
 * @routine C1:B411 MapTileRollUpOddDots
 * @routine C1:B478 MapTileRollUpEvenDots
 * @routine C1:B4DF MapTileRollDownOddDots
 * @routine C1:B546 MapTileRollDownEvenDots
 * WHAT IT DOES: The next frame of a tile that rolls upwards or downwards, with every second column a dot further, so that the tile goes half
 * a dot a frame.
 */
enum { ODD_DOTS = 0x55, EVEN_DOTS = 0xAA };
static void odd_dots_up(u8 *to, const u8 *from) { roll_columns(to, from, 1, ODD_DOTS); }
static void even_dots_up(u8 *to, const u8 *from) { roll_columns(to, from, 1, EVEN_DOTS); }
static void odd_dots_down(u8 *to, const u8 *from) { roll_columns(to, from, -1, ODD_DOTS); }
static void even_dots_down(u8 *to, const u8 *from) { roll_columns(to, from, -1, EVEN_DOTS); }

/*
 * @routine C1:C491 MapTileRollUp
 * @routine C1:C50A MapTileRollDown
 * WHAT IT DOES: The next frame of two tiles one above the other, a row further up or down; the row that leaves comes in on the other side.
 */
static void roll_pair(u8 *to, const u8 *from, int by)
{
    for (int half = 0; half < TILE; half += HALF_TILE) {
        for (int row = 0; row < 2 * ROWS; row++) {
            int other = (row + by + 2 * ROWS) % (2 * ROWS);
            const u8 *taken = &from[other / ROWS * TILE + half + other % ROWS * 2];
            memcpy(&to[row / ROWS * TILE + half + row % ROWS * 2], taken, 2);
        }
    }
}

static void pair_up(u8 *to, const u8 *from) { roll_pair(to, from, 1); }
static void pair_down(u8 *to, const u8 *from) { roll_pair(to, from, -1); }

/* ---- a pair whose rows sway like water ---- */

/*
 * @routine C1:B6E9 MapTileWarpRow
 * WHAT IT DOES: Turns one byte of a row as far as its point of the wave says.
 * HOW: Points 1 to 7 go right by 1, 2, 2, 3, 2, 2, 1 dots, points 9 to 15 the same to the left, 0 and 8 not at all.
 */
static u8 warped(u8 row, int point)
{
    static const u8 to_the_left[FRAMES] = { 0, 7, 6, 6, 5, 6, 6, 7, 0, 1, 2, 2, 3, 2, 2, 1 };
    return dots_left(row, to_the_left[point]);
}

/*
 * @routine C1:B6B4 MapTileWarp
 * @routine C1:B6BF MapTileWarpPlanes
 * WHAT IT DOES: Bends the rows of one tile into the wave, each one point further on than the row above.
 */
static void warp(u8 *tile, int point)
{
    for (int half = 0; half < TILE; half += HALF_TILE) {
        for (int i = 0; i < HALF_TILE; i++)
            tile[half + i] = warped(tile[half + i], (point + i / 2) % FRAMES);
    }
}

/*
 * @routine C1:B687 MapTileWave
 * WHAT IT DOES: Makes the 16 frames of a pair of tiles whose rows sway to the left and right in a wave.
 * HOW: Every frame starts one row further into the wave than the one before. The second tile of the pair is half a wave, 8 rows, ahead of
 * the first. The original copied the pair one byte too far, where the next moving tile then came to lie.
 */
static void make_wave(u8 *frames)
{
    for (int i = 1; i < FRAMES; i++)
        memcpy(&frames[i * PAIR], frames, PAIR);
    for (int i = 0; i < FRAMES; i++) {
        warp(&frames[i * PAIR], i);
        warp(&frames[i * PAIR + TILE], (i + FRAMES / 2) % FRAMES);
    }
}

/*
 * @routine C1:B5D4 MapTilePairTranspose
 * @routine C1:B609 MapTilePlaneTranspose
 * @routine C1:B66E MapTileDealBits
 * WHAT IT DOES: Mirrors both tiles of a pair along their diagonal, so that rows become columns.
 */
static void transpose_pair(u8 *pair)
{
    for (int half = 0; half < PAIR; half += HALF_TILE) {
        for (int plane = 0; plane < 2; plane++) {
            u8 columns[ROWS] = { 0 };
            for (int row = 0; row < ROWS; row++) {
                for (int column = 0; column < ROWS; column++)
                    columns[column] = (u8)(columns[column] << 1 | (pair[half + plane + 2 * row] >> (7 - column) & 1));
            }
            for (int row = 0; row < ROWS; row++)
                pair[half + plane + 2 * row] = columns[row];
        }
    }
}

/*
 * @routine C1:B5AD MapTileWaveUpright
 * WHAT IT DOES: Makes the 16 frames of a pair of tiles whose columns sway up and down.
 * HOW: Lays the pair on its side, has the frames made with rows that sway to the left and right, and then turns every frame back.
 */
static void make_upright_wave(u8 *frames)
{
    transpose_pair(frames);
    make_wave(frames);
    for (int i = 0; i < FRAMES; i++)
        transpose_pair(&frames[i * PAIR]);
}

/* ---- the kinds ---- */

/* Makes the frames behind the first; two ways of making one take turns. */
static void make_frames(u8 *frames, int size, int count, NextFrame *first, NextFrame *second)
{
    for (int i = 1; i < count; i++) {
        u8 *to = &frames[i * size];
        (i % 2 != 0 ? first : second)(to, to - size);
    }
}

/*
 * @routine C1:C1A1 MapTilesMoveByKind
 * @routine C1:C162 MapTilesSwayLeft
 * @routine C1:C175 MapTilesSwayRight
 * @routine C1:C188 MapTilesAllLeft
 * @routine C1:C195 MapTilesAllRight
 * WHAT IT DOES: Makes all frames of a moving tile, by its kind of movement.
 * HOW: The kinds 0 to 3, 6 and 7 are one tile, the others a pair. The maps have 1, 4, 6, 7, 9 and 12. An original bug in kind 11: the loop
 * does not count its steps but goes on to the end of the memory, always with the same 16 frames; those of the moving tiles behind it in the
 * list would then come to lie where the map's fields go. No list has the kind, so nothing of that is ever seen.
 */
void MapTileMakeFrames(MovingTile *moving)
{
    u8 *frames = moving->frames;

    switch (moving->kind) {
    case 0: make_frames(frames, TILE, 16, even_left, odd_left); break;
    case 1: make_frames(frames, TILE, 16, even_right, odd_right); break;
    case 2: make_frames(frames, TILE, 8, all_left, all_left); break;
    case 3: make_frames(frames, TILE, 8, all_right, all_right); break;
    case 4: make_wave(frames); break;
    case 5: make_upright_wave(frames); break;
    case 6: make_frames(frames, TILE, 16, odd_dots_up, even_dots_up); break;
    case 7: make_frames(frames, TILE, 16, odd_dots_down, even_dots_down); break;
    case 8: make_frames(frames, PAIR, 32, pair_even_left, pair_odd_left); break;
    case 9: make_frames(frames, PAIR, 32, pair_even_right, pair_odd_right); break;
    case 10: make_frames(frames, PAIR, 16, pair_all_left, pair_all_left); break;
    case 11: make_frames(frames, PAIR, 16, pair_all_right, pair_all_right); break;
    case 12: make_frames(frames, PAIR, 4, pair_even_mirror, pair_odd_mirror); break;
    case 13: make_frames(frames, PAIR, 2, pair_all_mirror, pair_all_mirror); break;
    case 14: make_frames(frames, PAIR, 16, pair_up, pair_up); break;
    default: make_frames(frames, PAIR, 16, pair_down, pair_down); break;
    }
}
