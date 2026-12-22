/* A band across the screen in which the map's first layer is cut away, for the map behind door 0. */
#include "engine/map_screen.h"

#include "data/data.h"
#include "engine/vertical_blank.h"
#include "video/video.h"
#include "video/view.h"

enum { WINDOW_LINES = 31 };             /* the first pair of data.band_rows is the row of the band; the 31 behind it are edges */

/* Where the first layer is cut out: nowhere for so many lines of the screen and above it, then on 31 lines between the edges that the data has. */
static void lay_out_window(int first)
{
    enum { NO_LEFT = 1, NO_RIGHT = 0 };

    video_lines_same(LINE_WINDOW_1_LEFT, -VIEW_Y_MOST, VIEW_Y_MOST + first, NO_LEFT);
    video_lines_same(LINE_WINDOW_1_RIGHT, -VIEW_Y_MOST, VIEW_Y_MOST + first, NO_RIGHT);
    for (int i = 0; i < WINDOW_LINES; i++) {
        const u8 *edges = &data.band_rows[2 * (1 + i)];

        video_lines_same(LINE_WINDOW_1_LEFT, first + i, 1, edges[0]);
        video_lines_same(LINE_WINDOW_1_RIGHT, first + i, 1, edges[1]);
    }
    video_lines_same(LINE_WINDOW_1_LEFT, first + WINDOW_LINES, 1, NO_LEFT);
    video_lines_same(LINE_WINDOW_1_RIGHT, first + WINDOW_LINES, 1, NO_RIGHT);
}

/* Three rows of the text's layer, each of two tiles in turn. */
static void lay_out_rows(int row)
{
    enum { ROWS = 3, WIDTH = 32 };
    static const u16 pairs[ROWS][2] = { { 0x3020, 0x3021 }, { 0x3022, 0x3023 }, { 0x3424, 0x3425 } };

    for (int i = 0; i < ROWS; i++) {
        u16 words[WIDTH];

        for (int x = 0; x < WIDTH; x++)
            words[x] = pairs[i][x % 2];
        video_map(MAP_TEXT, 0, row + i, WIDTH, 1, words);
    }
    video_text_sides(row, ROWS, pairs);
}

/*
 * @routine C2:CEC1 MapBandSetUp
 * @routine C2:C7B2 MapBandSetChannels
 * WHAT IT DOES: Puts a band of three rows of tiles across the text's layer and cuts the first layer away there.
 * HOW: The original also moves the second layer by two dots and one. Both layers hold the same rock and are mixed half and half, so
 * that every stone was seen twice; here they stay in step. The window begins one line before eight times the row. The text's layer
 * is in front of everything on the first 96 lines only.
 */
void MapBandSetUp(void)
{
    enum { FIRST_TILE = 0x20, TILES = 6, LINES_IN_FRONT = 96, TILE_LINES = 8 };
    int row = data.band_rows[0];

    video_tiles(TILES_TEXT, FIRST_TILE, data.band_tiles, TILES);
    lay_out_rows(row);

    ScreenShadingOff();
    video_lines_clear_all();
    lay_out_window(row * TILE_LINES - 1);
    video_lines_same(LINE_TEXT_IN_FRONT, -VIEW_Y_MOST, VIEW_Y_MOST + LINES_IN_FRONT, true);
    video_lines_same(LINE_TEXT_IN_FRONT, LINES_IN_FRONT, 1, false);
    picture.window_use[0] = (WindowUse){ .first = true };
    picture.window_use[1] = (WindowUse){ .first = true };
    picture.window_use[2] = (WindowUse){ .first = true, .first_outside = true };
    picture.window_main = SHOW_1;
}
