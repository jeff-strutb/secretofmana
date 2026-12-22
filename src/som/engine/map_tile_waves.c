/* The moving tiles of a map: making the frames of a pair of tiles that ripples. */
#include "som.h"

enum { PAIR_SIZE = 0x40, WAVE_FRAMES = 16, PLANES_SIZE = 0x10 };

/*
 * @routine C1:B5AD MapTileWaveUpright
 * WHAT IT DOES: Makes the 16 frames of a pair of tiles whose columns sway up and
 * down.
 * HOW: Lays the pair on its side, has the frames made with rows that sway to the
 * left and right, and then turns every frame back.
 * WAITS: no.
 * Entry: the pair in $06. Exit: the place behind the frames in $06 and as the result.
 */
u16 MapTileWaveUpright(void)
{
    u16 first = rd16(scratch_g);
    MapTilePairTranspose();
    (void)MapTileWave();
    wr16(scratch_g, first);

    u16 frame = first;
    for (u8 left = WAVE_FRAMES; left != 0; left--) {
        MapTilePairTranspose();
        frame = (u16)(rd16(scratch_g) + PAIR_SIZE);
        wr16(scratch_g, frame);
    }
    return frame;
}

/*
 * @routine C1:B5D4 MapTilePairTranspose
 * WHAT IT DOES: Mirrors both tiles of a pair along their diagonal, so that rows
 * become columns.
 * HOW: Does the eight bit planes one after the other. Two planes lie byte by byte
 * between each other, and 16 bytes on come the next two.
 * WAITS: no.
 * Entry: the pair in $06. Exit: nothing.
 */
void MapTilePairTranspose(void)
{
    u8 plane = 0;
    for (u8 two_planes = 0; two_planes < 4; two_planes++) {
        plane = MapTilePlaneTranspose(plane);
        plane = MapTilePlaneTranspose((u8)(plane + 1));
        plane = (u8)(plane + PLANES_SIZE - 1);
    }
}

/*
 * @routine C1:B609 MapTilePlaneTranspose
 * WHAT IT DOES: Mirrors one bit plane of a tile along the diagonal.
 * HOW: Feeds its eight rows, top to bottom, to a routine that deals the bits of
 * each out to $08 to $0F. Those then hold the columns, and are written back as
 * the rows, from the last to the first.
 * WAITS: no.
 * Entry: the tile in $06, the offset of the plane's first row. Exit: the same offset.
 */
u8 MapTilePlaneTranspose(u8 y)
{
    u32 plane = AT(0x7F, rd16(scratch_g));
    for (u8 row = 0; row < 8; row++) {
        MapTileDealBits(rd8(plane + (u8)(y + 2 * row)));
    }
    for (int row = 7; row >= 0; row--) {
        wr8(plane + (u8)(y + 2 * row), rd8(scratch_i + (u32)row));
    }
    return y;
}

/*
 * @routine C1:B66E MapTileDealBits
 * WHAT IT DOES: Deals the eight dots of a row out to eight columns.
 * HOW: Shifts the bits, the highest first, into the low ends of $08 to $0F.
 * WAITS: no.
 * Entry: the row. Exit: nothing.
 */
void MapTileDealBits(u8 a)
{
    for (u8 column = 0; column < 8; column++) {
        u8 dots = rd8(scratch_i + column);
        wr8(scratch_i + column, (u8)(dots << 1 | a >> 7));
        a = (u8)(a << 1);
    }
}

/*
 * @routine C1:B687 MapTileWave
 * WHAT IT DOES: Makes the 16 frames of a pair of tiles whose rows sway to the left
 * and right in a wave.
 * HOW: Fills 15 more frames with the picture by a block move that reads what it
 * has just written; it goes one byte too far. Then it warps every frame, each
 * starting one row further into the wave than the one before. The second tile of
 * the pair is half a wave, 8 rows, ahead of the first.
 * WAITS: no.
 * Entry: the pair in $06. Exit: the place behind the frames in $06 and as the result.
 */
u16 MapTileWave(void)
{
    u16 pair = rd16(scratch_g);
    move_up(AT(0x7F, pair + PAIR_SIZE), AT(0x7F, pair), PAIR_SIZE * (WAVE_FRAMES - 1) + 1);

    u16 end = 0;
    for (u8 phase = 0; phase < WAVE_FRAMES; phase++) {
        (void)MapTileWarp(phase);
        end = MapTileWarp((u8)((phase + 8) & 0x0F));
    }
    return end;
}

/*
 * @routine C1:B6B4 MapTileWarp
 * WHAT IT DOES: Bends the rows of one tile into the wave.
 * HOW: Does the first two bit planes and then the other two, both from the same
 * point of the wave.
 * WAITS: no.
 * Entry: the tile in $06, the point of the wave (0 to 15). Exit: the next tile in
 * $06 and as the result.
 */
u16 MapTileWarp(u8 x)
{
    (void)MapTileWarpPlanes(x);
    return MapTileWarpPlanes(x);
}

/*
 * @routine C1:B6BF MapTileWarpPlanes
 * WHAT IT DOES: Bends the eight rows of two bit planes into the wave.
 * HOW: Each row goes sideways as far as its point of the wave says; the next row
 * is one point on, and after point 15 comes 0.
 * WAITS: no.
 * Entry: the planes in $06, the point of the wave for the first row. Exit: the
 * place 16 bytes on in $06 and as the result.
 */
u16 MapTileWarpPlanes(u8 x)
{
    u32 planes = AT(0x7F, rd16(scratch_g));
    u8 point = x;
    for (u8 row = 0; row < PLANES_SIZE; row += 2) {
        wr8(planes + row, MapTileWarpRow(rd8(planes + row), point));
        wr8(planes + row + 1, MapTileWarpRow(rd8(planes + row + 1), point));
        point = (u8)(point + 1);
        if (point >= 16) {
            point = 0;
        }
    }
    u16 next = (u16)(rd16(scratch_g) + PLANES_SIZE);
    wr16(scratch_g, next);
    return next;
}

/*
 * @routine C1:B6E9 MapTileWarpRow
 * WHAT IT DOES: Turns one byte of a row as far as its point of the wave says.
 * HOW: Points 1 to 7 go right by 1, 2, 2, 3, 2, 2, 1 dots, points 9 to 15 the same
 * to the left, 0 and 8 not at all. To the right a second copy of the byte in $00
 * is shifted along, whose lowest bit comes back in at the top.
 * WAITS: no.
 * Entry: the byte, the point of the wave. Exit: the byte turned.
 */
u8 MapTileWarpRow(u8 a, u8 x)
{
    u8 dots;
    wr8(scratch_a, a);
    switch (x) {
    case 0: case 8:
        dots = 0;
        break;
    case 1: case 7: case 9: case 15:
        dots = 1;
        break;
    case 4: case 12:
        dots = 3;
        break;
    default:
        dots = 2;
        break;
    }
    for (; dots != 0; dots--) {
        if (x < 8) {
            u8 copy = rd8(scratch_a);
            wr8(scratch_a, copy >> 1);
            a = (u8)(a >> 1 | copy << 7);
        } else {
            a = (u8)(a << 1 | a >> 7);
        }
    }
    return a;
}
