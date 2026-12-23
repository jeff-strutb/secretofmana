/* window_close.c: closing a window, a step a frame, and clearing the text in it. */
#include <string.h>

#include "menu/text_inside.h"
#include "plus/plus.h"
#include "video/video.h"

enum { STEP_SHRINK_ROWS, STEP_FLATTEN, STEP_SHRINK_SIDES, STEP_SQUARE, STEP_END };

enum { NO_TILE = 0 };

/*
 * @routine C0:0644 WindowClearRows
 * WHAT IT DOES: Empties half of the window's rows, from the place where the text goes on; it ends up below them.
 */
static void clear_rows(void)
{
    u16 empty = WindowHasNoFrame() ? NO_TILE : TILE_INSIDE;

    for (int i = 0; i < text.rows / 2; i++, text.row++) {
        for (int column = 0; column < text.columns; column++)
            WindowPutTile(text.row, text.left_column + column, empty);
    }
    text.column = text.left_column;
    text.clear_step++;
}

/*
 * @routine C0:06A8 WindowClearEnd
 * WHAT IT DOES: The page is empty: the text goes on at its top, behind the order if one stands there.
 */
void WindowClearEnd(void)
{
    TextStartPage();
    text.clear_step = 0;
    text.order = 0;
    if (!text.state.no_order_there)
        g.text_pointer++;
    text.state = (TextState){ 0 };
    text.open_step = 0;
    text.clears_inside = false;
}

/*
 * @routine C0:062A WindowClearUpperHalf
 * @routine C0:0638 WindowClearLowerHalf
 */
static void clear_step(void)
{
    enum { UPPER_HALF, LOWER_HALF };

    if (text.clear_step == UPPER_HALF) {
        text.row = text.top_row;
        clear_rows();
    } else if (text.clear_step == LOWER_HALF) {
        clear_rows();
    } else {
        WindowClearEnd();
    }
}

/*
 * @routine C0:12FF TextPageTurn
 * WHAT IT DOES: The order that empties the page for new text.
 */
void TextPageTurn(void)
{
    if (g.text_mode == TEXT_OF_SPRITES) {
        text.clears_inside = true;
        WindowFlightClearStep();
    } else {
        clear_step();
    }
}

/* Moves what stands in one cell to the next one. */
static void pull_tile(int row, int column, int to_row, int to_column)
{
    u16 tile = WindowPutTile(row, column, NO_TILE);

    WindowPutTile(to_row, to_column, tile);
}

/* Takes the outer row of the window away: the frame moves one row inwards. */
static void pull_row(int row, int in)
{
    for (int i = 0; i < text.columns; i++)
        pull_tile(row, text.left + i, row + in, text.left + i);
}

/* From here on the size is that with the frame. A message's window goes from the screen at once: only the closing itself still
   takes its frames. */
static void close_start(void)
{
    RowColumn place;

    if (text.kind == WINDOW_MESSAGE) {
        text.map_empty = true;
        g.text_status.runs = true;
        g.text_status.update = true;
        g.text_window_open = false;
    }
    place = WindowLoadPlace();
    text.closing = true;
    text.left = place.column;
    text.right = place.column + text.columns + 1;
    text.top = place.row;
    text.bottom = place.row + text.rows + 1;
    text.columns += 2;
}

/*
 * @routine C0:06EA WindowCloseShrinkRows
 * WHAT IT DOES: The top row moves one down and the bottom row one up, until the two meet. Then two tiles come for the rows that
 * are left: one with a line at its foot, and an empty one.
 */
static void close_shrink_rows(void)
{
    static const u8 line_tiles[2][16] = { { [14] = 0xFF } };

    if (!text.closing)
        close_start();
    pull_row(text.top, 1);
    text.rows_left--;
    if (text.rows_left != 0) {
        pull_row(text.bottom, -1);
        text.top++;
        text.bottom--;
        text.rows_left--;
        if (text.rows_left != 0)
            return;
    }
    if (TextIsShownNow())
        video_tiles(TILES_TEXT, TILE_CORNER, line_tiles, COUNT(line_tiles));
    TextAskScreenUpdate((TextStatus){ .runs = true, .tiles = true, .update = true });
    text.close_step = STEP_FLATTEN;
}

/*
 * @routine C0:07E0 WindowCloseFlatten
 * WHAT IT DOES: The two rows that are left lose their ornaments, but not in a "New Game +". A window without a frame gives the skin its
 * background back, and is closed.
 */
static void close_flatten(void)
{
    if (WindowHasNoFrame()) {
        text.close_step = STEP_END;
        g.skin_backgrounds[g.window_skin] = text.pattern_kept;
        return;
    }
    for (int i = 0; i < text.columns && !plus(PLUS_FANCY_TEXT_BOX_TRANSITIONS); i++) {
        WindowPutTile(text.top, text.left + i, TILE_CORNER);
        WindowPutTile(text.top + 1, text.left + i, TILE_CORNER | TILE_FLIP_Y);
    }
    text.close_step = STEP_SHRINK_SIDES;
    text.columns_left = text.columns - 2;
}

/*
 * @routine C0:0B36 WindowPullLeftColumn
 * @routine C0:0B1D WindowPullRightColumn
 * WHAT IT DOES: Takes the outer column of the two rows away; true when only two columns are left.
 */
static bool pull_column(int *column, int in)
{
    pull_tile(text.top, *column, text.top, *column + in);
    pull_tile(text.top + 1, *column, text.top + 1, *column + in);
    *column += in;
    text.columns_left--;
    return text.columns_left == 0;
}

/*
 * @routine C0:0844 WindowCloseShrinkSides
 * WHAT IT DOES: Two columns go on the left and two on the right.
 */
static void close_shrink_sides(void)
{
    for (int pair = 0; pair < 2; pair++) {
        if (pull_column(&text.left, 1) || pull_column(&text.right, -1)) {
            text.close_step = STEP_SQUARE;
            return;
        }
    }
}

/*
 * @routine C0:089E WindowCloseSquare
 * WHAT IT DOES: Takes the last four tiles away.
 */
static void close_square(void)
{
    for (int i = 0; i < 2; i++) {
        WindowPutTile(text.top + i, text.left, NO_TILE);
        WindowPutTile(text.top + i, text.left + 1, NO_TILE);
    }
    text.close_step = STEP_END;
}

/*
 * @routine C0:08C3 WindowCloseEnd
 * WHAT IT DOES: The text goes on behind the order, without a window; after a choice at the word chosen.
 * HOW: Original: when the money's window is closed the talk's counts as closed too, and one that is still there loses its colours.
 */
void WindowCloseEnd(void)
{
    enum { CELLS_EMPTIED = 22 };        /* of the map's first row */

    if (text.kind != WINDOW_MONEY)
        memset(g.window_map, 0, CELLS_EMPTIED * sizeof(g.window_map[0]));
    text.close_step = STEP_SHRINK_ROWS;
    text.closing = false;
    text.order = 0;
    if (!g.text_status.answered)
        g.text_pointer++;
    if (text.kind == WINDOW_MONEY)
        text.money_open = false;
    else
        text.talk_open = false;
    text.state.stopped = !text.talk_open;
    TextGoBackToPlace();
}

/*
 * @routine C0:0611 TextOrderCloseWindow
 * WHAT IT DOES: The order that closes the window.
 */
void TextOrderCloseWindow(void)
{
    if (g.text_mode == TEXT_OF_SPRITES) {
        WindowFlightCloseStep();
        return;
    }
    switch (text.close_step) {
    case STEP_SHRINK_ROWS:
        close_shrink_rows();
        break;
    case STEP_FLATTEN:
        close_flatten();
        break;
    case STEP_SHRINK_SIDES:
        close_shrink_sides();
        break;
    case STEP_SQUARE:
        close_square();
        break;
    case STEP_END:
        WindowCloseEnd();
        break;
    }
}
