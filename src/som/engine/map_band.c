/* A band across the screen in which the map's first layer is cut away, for the map behind door 0. */
#include "som.h"

enum { TO_VRAM_WORDS = 0x1801, CHANNEL_7 = 0x80 };
/* Where the tables of the two line effects are built, in bank $7E. */
enum { WINDOW_TABLE = 0xEF00, MODE_TABLE = 0xEF20, WINDOW_LINES = 0xEF80 };

/*
 * @routine C2:C7B2 MapBandSetChannels
 * WHAT IT DOES: Sets up the two line effect channels of the band.
 * HOW: Channel 3 writes both edges of the first window from a table of pointers at $7E:EF00, channel 2 the
 * background mode from a plain table at $7E:EF20.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapBandSetChannels(void)
{
    wr16(DMAP3, 0x2641);
    wr16(A1T3L, WINDOW_TABLE);
    wr16(A1B3, 0x007E);
    wr16(DAS3H, 0x7E00);
    wr16(DMAP2, 0x0500);
    wr16(A1T2L, MODE_TABLE);
    wr16(A1B2, 0x007E);
}

/* A row of the band: two tiles in turn, 32 in all. */
static void row_of_pairs(u16 left, u16 right)
{
    for (int i = 0; i < 16; i++) {
        wr16(VMDATAL, left);
        wr16(VMDATAL, right);
    }
}

/*
 * @routine C2:CEC1 MapBandSetUp
 * WHAT IT DOES: Puts a band of three rows of tiles across the third layer and cuts the first layer away
 * there.
 * HOW: Moves the second layer's scroll by 2 and 1 dots. Six tiles from C8:0380 go to the third layer's
 * tile $20 on, three rows of them into its tile map; the first byte at C8:0340 is the row. The rest of the
 * 128 bytes there are the edges of the window for each line, copied to $7E:EF80, where the first pair
 * becomes 1 and 0, a window of no width. The window's table: that pair for four times the row and once
 * more less one line, then 31 lines of their own, then the first pair again. The background mode is 9 for
 * 96 lines and 1 below. Bits 2 and 3 of $2C let the vertical blank start channels 2 and 3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapBandSetUp(void)
{
    enum { TILES = 0x4100, TILE_MAP = 0x5800, EDGE_BYTES = 0x80 };

    wr16(layer_2_shown_x, (u16)(rd16(layer_2_shown_x) - 2));
    wr16(layer_2_shown_y, (u16)(rd16(layer_2_shown_y) - 1));

    wr16(A1T7L, 0x0380);
    wr8(A1B7, 0xC8);
    wr16(DMAP7, TO_VRAM_WORDS);
    wr16(DAS7L, 0x0060);
    wr8(VMAIN, 0x80);
    wr16(VMADDL, TILES);
    wr8(MDMAEN, CHANNEL_7);

    wr16(VMADDL, (u16)(rd8(band_rows) << 5) | TILE_MAP);
    row_of_pairs(0x3020, 0x3021);
    row_of_pairs(0x3022, 0x3023);
    row_of_pairs(0x3424, 0x3425);

    for (u32 i = 0; i < EDGE_BYTES; i += 2) {
        wr16(band_window_edges + i, rd16(band_rows + i));
    }
    wr16(band_window_edges, 0x0001);
    wr16(flight_ground_shown + 769, WINDOW_LINES);
    wr16(flight_ground_shown + 772, WINDOW_LINES);
    wr16(flight_ground_shown + 778, WINDOW_LINES);
    wr16(flight_ground_shown + 775, WINDOW_LINES + 2);
    wr16(band_mode_table, W(9, 96));
    wr16(band_mode_table + 2, W(1, 96));
    wr16(band_mode_table + 4, 0);
    MapBandSetChannels();

    wr8(flight_ground_shown + 780, 0);
    u8 lines = (u8)(rd8(band_rows) << 2);
    wr8(band_window_table, lines);
    wr8(flight_ground_shown + 771, (u8)(lines - 1));
    wr8(flight_ground_shown + 774, 0x80 | 31);
    wr8(flight_ground_shown + 777, 64);
    wr8(line_effect_channels, 0x0C);
    wr8(W12SEL, 0x22);
    wr8(W34SEL, 0x03);
    wr8(TMW, 0x01);
}
