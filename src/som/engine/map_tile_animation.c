/* The moving tiles of a map: choosing the frame each one shows and what the screen is sent. */
#include "som.h"

/*
 * There are up to 16 moving tiles, each with a record of 16 bytes at $7F:8200
 * and a second one at $7F:8300. The vertical blank sends what is marked there.
 */
enum { ANIMATED_TILES = 0x0F, SEND_TILES = 0x80, RECORD_SIZE = 0x10 };

/*
 * @routine C1:BFE0 MapAnimateTiles
 * WHAT IT DOES: Gives every moving tile of the map its next frame when its time is up.
 * HOW: Each record counts frames down; when the count falls below 0 it starts
 * again, the record is marked for sending and the next frame is chosen. At the
 * end bit 7 of $9A tells the vertical blank to look at the marks. The low four
 * bits of $9A are the number of tiles; were they 0 with another bit set, the
 * count would run through 256 records.
 * WAITS: no.
 * Entry: a value to hand on. Exit: that value, or what the last tile's kind left.
 */
u8 MapAnimateTiles(u8 y)
{
    u8 tiles = rd8(moving_tiles);
    if (tiles == 0) {
        return y;
    }
    wr8(scratch_a, tiles & ANIMATED_TILES);
    wr8(scratch_e, 0x7F);
    wr8(scratch_b, 0);
    do {
        u8 record = rd8(scratch_b);
        wr8(moving_tile_send + record, 0);
        if (dec8(moving_tile_timer + record) & 0x80) {
            wr8(moving_tile_timer + record, rd8(moving_tile_pace + record));
            inc8(moving_tile_send + record);
            y = MapTileNextFrame(record, rd8(moving_tile_kind + record));
        }
        wr8(scratch_b, (u8)(rd8(scratch_b) + RECORD_SIZE));
    } while (dec8(scratch_a) != 0);
    set8(moving_tiles, SEND_TILES);
    return y;
}

/* The next whole frame: where it lies and where in video memory it goes. */
static void send_whole_frame(u8 record, u16 frame_size, u16 mask)
{
    u16 at = (u16)(rd16(moving_tile_at + record) + frame_size) & mask;
    wr16(moving_tile_at + record, at);
    wr16(moving_tile_source + record, (u16)(at + rd16(moving_tile_frames + record)));
    wr16(moving_tile_target + record, rd16(moving_tile_vram + record));
}

/* The next row of the frames. A row is two bytes at each of the places 16 bytes
   apart; when the eight rows of the first place are done, `skip` more bytes lead
   to the next frame. A tile has two such places, a pair of tiles four. */
static u8 send_row(u8 record, u16 skip, u16 mask)
{
    bool carry = false;
    u16 at = add16(rd16(moving_tile_at + record), 2, &carry);
    wr16(scratch_c, at & 0x10 ? skip : 0);
    at = add16(at, rd16(scratch_c), &carry) & mask;
    wr16(moving_tile_at + record, at);
    wr16(scratch_c, add16(at, rd16(moving_tile_frames + record), &carry));

    u32 row = AT(0x7F, rd16(scratch_c));
    bool pair = skip != 0x10;
    wr16(moving_row_word_1 + record, rd16(row));
    wr16(moving_row_word_2 + record, rd16(row + 0x10));
    if (pair) {
        wr16(moving_row_word_3 + record, rd16(row + 0x20));
        wr16(moving_row_word_4 + record, rd16(row + 0x30));
    }

    u16 to = (u16)((at & 0x0F) >> 1);
    to = (u16)(to + rd16(moving_tile_vram + record));
    wr16(moving_row_target_1 + record, to);
    to |= 8;
    wr16(moving_row_target_2 + record, to);
    if (pair) {
        to ^= 0x18;
        wr16(moving_row_target_3 + record, to);
        to |= 8;
        wr16(moving_row_target_4 + record, to);
    }
    return pair ? 0x30 : 0x10;
}

/*
 * @routine C1:C026 MapTileNextFrame
 * WHAT IT DOES: Moves one moving tile on and notes what is to be sent to the screen.
 * HOW: The kind of movement says how. Most kinds send a whole new frame of one tile
 * or of a pair: 16 frames of one tile (0, 1, 6, 7), 16 of a pair (4, 5 and from
 * 14 on), 32 of a pair (8, 9), 4 of a pair (12). The kinds 2, 3 (8 frames of one
 * tile), 10, 11 (16 of a pair) and 13 (2 of a pair) send one row each time, so
 * that the new frame comes in from top to bottom. Places in the frames wrap by a
 * mask.
 * WAITS: no.
 * Entry: the record's offset, the kind. Exit: the kind, or for those that send rows
 * the offset of the last bytes fetched ($10 or $30).
 */
u8 MapTileNextFrame(u8 x, u8 y)
{
    switch (y) {
    case 0: case 1: case 6: case 7:
        send_whole_frame(x, 0x20, 0x1E0);
        return y;
    case 2: case 3:
        return send_row(x, 0x10, 0x0FF);
    case 8: case 9:
        send_whole_frame(x, 0x40, 0x7C0);
        return y;
    case 10: case 11:
        return send_row(x, 0x30, 0x3FF);
    case 12:
        send_whole_frame(x, 0x40, 0x0FF);
        return y;
    case 13:
        return send_row(x, 0x30, 0x07F);
    default:
        send_whole_frame(x, 0x40, 0x3C0);
        return y;
    }
}
