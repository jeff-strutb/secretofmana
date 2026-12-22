/* The moving tiles of a map: making the frames that roll a tile left, right, up or down. */
#include "som.h"

/*
 * The frames are made once, when the map is loaded, in bank $7F. A tile has 32
 * bytes: eight rows of two bytes for its first two bit planes, then eight rows
 * for the other two. $06 is the frame at hand; each routine makes the next one
 * right behind it, moves $06 on to that, and leaves $08 there too.
 */
enum {
    TILE_SIZE = 0x20,
    LAST_ROW_LOW = 0x0E,    /* of the first two bit planes */
    FIRST_ROW_HIGH = 0x10,  /* of the other two */
    LAST_ROW_HIGH = 0x1E,
    ODD_DOTS = 0x5555,      /* every second dot of a row, in both its bit planes */
    EVEN_DOTS = 0xAAAA
};

static void next_frame_begin(void)
{
    wr16(scratch_i, (u16)(rd16(scratch_g) + TILE_SIZE));
}

static u16 next_frame_done(void)
{
    u16 frame = rd16(scratch_i);
    wr16(scratch_g, frame);
    return frame;
}

static u8 dots_left(u8 row)
{
    return (u8)(row << 1 | row >> 7);
}

static u8 dots_right(u8 row)
{
    return (u8)(row >> 1 | row << 7);
}

/*
 * @routine C1:B2F7 MapTileRollLeftFirstBytes
 * WHAT IT DOES: Makes the next frame of a tile that rolls to the left, moving only
 * half of its bytes.
 * HOW: Of every four bytes the first two are turned left by a dot and the other
 * two are copied. MapTileRollLeftLastBytes then moves the others, so that the
 * rows take turns and the tile goes half a dot a frame.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
 */
void MapTileRollLeftFirstBytes(void)
{
    next_frame_begin();
    u32 from = AT(0x7F, rd16(scratch_g)), to = AT(0x7F, rd16(scratch_i));
    for (u8 i = 0; i < TILE_SIZE; i += 4) {
        wr8(to + i, dots_left(rd8(from + i)));
        wr8(to + i + 1, dots_left(rd8(from + i + 1)));
        wr16(to + i + 2, rd16(from + i + 2));
    }
    (void)next_frame_done();
}

/*
 * @routine C1:B32A MapTileRollRightFirstBytes
 * WHAT IT DOES: Makes the next frame of a tile that rolls to the right, moving
 * only half of its bytes.
 * HOW: Of every four bytes the first two are turned right by a dot and the other
 * two are copied.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
 */
void MapTileRollRightFirstBytes(void)
{
    next_frame_begin();
    u32 from = AT(0x7F, rd16(scratch_g)), to = AT(0x7F, rd16(scratch_i));
    for (u8 i = 0; i < TILE_SIZE; i += 4) {
        wr8(to + i, dots_right(rd8(from + i)));
        wr8(to + i + 1, dots_right(rd8(from + i + 1)));
        wr16(to + i + 2, rd16(from + i + 2));
    }
    (void)next_frame_done();
}

/*
 * @routine C1:B35F MapTileRollLeftLastBytes
 * WHAT IT DOES: Makes the frame after that of MapTileRollLeftFirstBytes, moving
 * the other half of the bytes.
 * HOW: Of every four bytes the first two are copied and the other two are turned
 * left by a dot.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08, and as the
 * result.
 */
u16 MapTileRollLeftLastBytes(void)
{
    next_frame_begin();
    u32 from = AT(0x7F, rd16(scratch_g)), to = AT(0x7F, rd16(scratch_i));
    for (u8 i = 0; i < TILE_SIZE; i += 4) {
        wr16(to + i, rd16(from + i));
        wr8(to + i + 2, dots_left(rd8(from + i + 2)));
        wr8(to + i + 3, dots_left(rd8(from + i + 3)));
    }
    return next_frame_done();
}

/*
 * @routine C1:B392 MapTileRollRightLastBytes
 * WHAT IT DOES: Makes the frame after that of MapTileRollRightFirstBytes, moving
 * the other half of the bytes.
 * HOW: Of every four bytes the first two are copied and the other two are turned
 * right by a dot.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08, and as the
 * result.
 */
u16 MapTileRollRightLastBytes(void)
{
    next_frame_begin();
    u32 from = AT(0x7F, rd16(scratch_g)), to = AT(0x7F, rd16(scratch_i));
    for (u8 i = 0; i < TILE_SIZE; i += 4) {
        wr16(to + i, rd16(from + i));
        wr8(to + i + 2, dots_right(rd8(from + i + 2)));
        wr8(to + i + 3, dots_right(rd8(from + i + 3)));
    }
    return next_frame_done();
}

/*
 * @routine C1:B3C7 MapTileRollLeft
 * WHAT IT DOES: Makes the next frame of a tile that rolls to the left by a whole
 * dot a frame.
 * HOW: Turns each of the 32 bytes left by one, from the last to the first.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
 */
void MapTileRollLeft(void)
{
    next_frame_begin();
    u32 from = AT(0x7F, rd16(scratch_g)), to = AT(0x7F, rd16(scratch_i));
    for (int i = TILE_SIZE - 1; i >= 0; i--) {
        wr8(to + (u32)i, dots_left(rd8(from + (u32)i)));
    }
    (void)next_frame_done();
}

/*
 * @routine C1:B3E6 MapTileRollRight
 * WHAT IT DOES: Makes the next frame of a tile that rolls to the right by a whole
 * dot a frame.
 * HOW: Turns each of the 32 bytes right by one, from the last to the first.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
 */
void MapTileRollRight(void)
{
    next_frame_begin();
    u32 from = AT(0x7F, rd16(scratch_g)), to = AT(0x7F, rd16(scratch_i));
    for (int i = TILE_SIZE - 1; i >= 0; i--) {
        wr8(to + (u32)i, dots_right(rd8(from + (u32)i)));
    }
    (void)next_frame_done();
}

/*
 * @routine C1:B406 MapTileFramesEnd
 * WHAT IT DOES: Steps over the last frame of a tile, to where the next moving
 * tile's frames go.
 * HOW: Adds the 32 bytes of a tile to $06.
 * WAITS: no.
 * Entry: the last frame in $06. Exit: the free place in $06 and as the result.
 */
u16 MapTileFramesEnd(void)
{
    u16 end = (u16)(rd16(scratch_g) + TILE_SIZE);
    wr16(scratch_g, end);
    return end;
}

/* Rolls eight rows by one row, but only the dots of `moving`. The other dots stay.
   Each row takes them from the row a step further; the last row takes those the
   first one had, kept in $0A. */
static void roll_rows(u8 first, u8 last, int step, u16 moving)
{
    u32 from = AT(0x7F, rd16(scratch_g)), to = AT(0x7F, rd16(scratch_i));
    wr16(scratch_k, rd16(from + first) & moving);
    for (u8 row = first; row != last; row = (u8)(row + step)) {
        wr16(scratch_m, rd16(from + (u8)(row + step)) & moving);
        u16 staying = (u16)(rd16(from + row) & ~moving);
        wr16(to + row, staying | rd16(scratch_m));
    }
    u16 staying = (u16)(rd16(from + last) & ~moving);
    wr16(to + last, staying | rd16(scratch_k));
}

/*
 * @routine C1:B411 MapTileRollUpOddDots
 * WHAT IT DOES: Makes the next frame of a tile that rolls upwards, moving only
 * every second column.
 * HOW: Each row keeps the dots of mask $AAAA and takes those of $5555 from the row
 * below; the lowest takes them from the topmost. First for the first two bit
 * planes, then for the other two. MapTileRollUpEvenDots moves the other columns,
 * so the tile goes half a dot a frame.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
 */
void MapTileRollUpOddDots(void)
{
    next_frame_begin();
    roll_rows(0, LAST_ROW_LOW, 2, ODD_DOTS);
    roll_rows(FIRST_ROW_HIGH, LAST_ROW_HIGH, 2, ODD_DOTS);
    (void)next_frame_done();
}

/*
 * @routine C1:B478 MapTileRollUpEvenDots
 * WHAT IT DOES: Makes the frame after that of MapTileRollUpOddDots, moving the
 * other columns.
 * HOW: The same with the masks changed over.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
 */
void MapTileRollUpEvenDots(void)
{
    next_frame_begin();
    roll_rows(0, LAST_ROW_LOW, 2, EVEN_DOTS);
    roll_rows(FIRST_ROW_HIGH, LAST_ROW_HIGH, 2, EVEN_DOTS);
    (void)next_frame_done();
}

/*
 * @routine C1:B4DF MapTileRollDownOddDots
 * WHAT IT DOES: Makes the next frame of a tile that rolls downwards, moving only
 * every second column.
 * HOW: Goes from the lowest row to the topmost; each takes the dots of mask $5555
 * from the row above, the topmost from the lowest. Here the last two bit planes
 * come first.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
 */
void MapTileRollDownOddDots(void)
{
    next_frame_begin();
    roll_rows(LAST_ROW_HIGH, FIRST_ROW_HIGH, -2, ODD_DOTS);
    roll_rows(LAST_ROW_LOW, 0, -2, ODD_DOTS);
    (void)next_frame_done();
}

/*
 * @routine C1:B546 MapTileRollDownEvenDots
 * WHAT IT DOES: Makes the frame after that of MapTileRollDownOddDots, moving the
 * other columns.
 * HOW: The same with the masks changed over.
 * WAITS: no.
 * Entry: the frame at hand in $06. Exit: the new frame in $06 and $08.
 */
void MapTileRollDownEvenDots(void)
{
    next_frame_begin();
    roll_rows(LAST_ROW_HIGH, FIRST_ROW_HIGH, -2, EVEN_DOTS);
    roll_rows(LAST_ROW_LOW, 0, -2, EVEN_DOTS);
    (void)next_frame_done();
}
