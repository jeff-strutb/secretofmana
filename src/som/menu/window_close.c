/* Closing a window, a step a frame, and clearing the text in it. */
#include "som.h"

enum { WINDOW_MESSAGE = 1, WINDOW_MONEY = 2 };
enum {
    FLIGHT_SCREEN = 7,          /* the background mode of the flight over the world */
    TILE_NOTHING = 0x0000, TILE_INSIDE = 0x0118, TILE_CORNER = 0x0120, FLIP_Y = 0x8000,
    SEND_TILES = 0x07,
    TEXT_KEPT = 0x80
};

/*
 * @routine C0:0611 TextOrderCloseWindow
 * WHAT IT DOES: Text order $51: closes the window, one step a frame.
 * HOW: The step in $A15E picks the routine. In the flight the window is made of sprites and closing it takes
 * two steps, which have a table of their own.
 * WAITS: no.
 * Entry: Y the text pointer. Exit: A (its high byte) and Y as the step leaves them.
 */
struct r_a16_y8 TextOrderCloseWindow(u16 text)
{
    u8 step = (u8)(rd8(window_close_step) << 1);
    u8 screen = rd8(text_mode);

    if (screen != FLIGHT_SCREEN) {
        return WindowCloseStepTable(step, screen, text);
    }
    return WindowCloseFlightStepTable(step, screen, (u8)text);
}

/*
 * @routine C0:062A WindowClearUpperHalf
 * WHAT IT DOES: First step of clearing the text: the upper half of the window's rows.
 * HOW: Sets the place to the start of the text and runs on into the clearing.
 * WAITS: no.
 * Entry: Y. Exit: A (its high byte) and Y as the clearing leaves them.
 */
struct r_a16_y8 WindowClearUpperHalf(u16 y)
{
    wr8(window_put_column, rd8(text_left_column));
    wr8(window_put_row, rd8(text_top_row));
    return WindowClearRows(y);
}

/*
 * @routine C0:0638 WindowClearLowerHalf
 * WHAT IT DOES: Second step of clearing the text: the lower half of the window's rows.
 * HOW: Goes on at the place where the first step ended.
 * WAITS: no.
 * Entry: Y. Exit: A (its high byte) and Y as the clearing leaves them.
 */
struct r_a16_y8 WindowClearLowerHalf(u16 y)
{
    wr8(window_put_column, rd8(text_column));
    wr8(window_put_row, rd8(text_row));
    return WindowClearRows(y);
}

/* One empty tile of the window's inside, or none at all for a window without tiles. */
static u16 clear_tile(void)
{
    return WindowPutTile(rd8(frameless_window_flag) != 0 ? TILE_NOTHING : TILE_INSIDE).a;
}

/*
 * @routine C0:0644 WindowClearRows
 * WHAT IT DOES: Fills half of the window's rows with empty tiles.
 * HOW: Two tiles at a time, row after row; an odd width has a single one at the end. The place where it
 * ends is kept for the other half.
 * WAITS: no.
 * Entry: Y. Exit: A (its high byte), and Y, which counts the pairs of tiles.
 */
struct r_a16_y8 WindowClearRows(u16 y)
{
    u16 a;

    wr8(window_rows_left, rd8(window_rows) >> 1);
    do {
        u8 columns = rd8(window_columns);
        wr8(window_columns_left, (u8)((columns >> 1) + (columns & 1)));
        do {
            a = clear_tile();
            inc8(window_put_column);
            if (!(rd8(window_columns_left) == 1 && rd8(window_columns) & 1)) {
                a = clear_tile();
            }
            y++;
            inc8(window_put_column);
        } while (dec8(window_columns_left) != 0);
        wr8(window_put_column, rd8(text_left_column));
        inc8(window_put_row);
    } while (dec8(window_rows_left) != 0);
    wr8(text_column, rd8(window_put_column));
    wr8(text_row, rd8(window_put_row));
    inc8(window_clear_step);
    return (struct r_a16_y8){ a, (u8)y };
}

/*
 * @routine C0:06A8 WindowClearEnd
 * WHAT IT DOES: Last step of clearing the text: writing starts again at the top left and the text goes on.
 * HOW: The text pointer moves on behind the order, unless bit 4 of the flags at $1D00 says that no order
 * stands there. The step counters go back to zero.
 * WAITS: no.
 * Entry: A (its high byte). Exit: A (its high byte), that of the text pointer if it moved.
 */
u16 WindowClearEnd(u16 a)
{
    TextStartPage();
    wr8(window_clear_step, 0);
    wr8(text_command, 0);
    u8 full = rd8(text_state) & 0x10;
    if (!full) {
        a = inc16(text_pointer);
    }
    wr8(text_state, full & 0xEE);
    wr8(window_clear_step, 0);
    wr8(window_open_step, 0);
    wr8(window_clears_inside, 0);
    return W(HI(a), full);
}

/*
 * @routine C0:06DA WindowCloseFlight
 * WHAT IT DOES: First step of closing a window in the flight: switches off the actor that shows it.
 * HOW: The first byte of the actor's record, whose address was kept, becomes 0.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte), that of the record's address.
 */
u16 WindowCloseFlight(void)
{
    u16 record = rd16(text_owner_flag);

    wr8(at_pointer + record, 0);
    inc8(window_close_step);
    return record;
}

/* Takes the outer row of the window away: it is emptied and the frame's tiles drawn one row further in. */
static u16 pull_row(bool down)
{
    u16 a;

    do {
        u16 tile = WindowPutEmptyTile().x;
        if (down) {
            inc8(window_put_row);
        } else {
            dec8(window_put_row);
        }
        a = WindowPutTile(tile).a;
        if (down) {
            dec8(window_put_row);
        } else {
            inc8(window_put_row);
        }
        inc8(window_put_column);
    } while (dec8(window_columns_left) != 0);
    return a;
}

/*
 * @routine C0:06EA WindowCloseShrinkRows
 * WHAT IT DOES: First step of closing a window: each frame the top row moves one tile down and the bottom
 * row one up, until the two meet.
 * HOW: The first time it takes the place and size from the tables, works out the four edges, and asks for
 * the message window to be sent, which else is only sent at the fighting code's word. At the end two
 * tiles, empty but for one row, are made to be sent and the next step is prepared. The original also reads
 * the byte behind the order and makes no use of it.
 * WAITS: no.
 * Entry: Y the text pointer. Exit: A (its high byte), and Y as the last work leaves it.
 */
struct r_a16_y8 WindowCloseShrinkRows(u16 text)
{
    struct r_a16_y8 out = { 0, (u8)text };

    if (rd8(window_work_byte) == 0) {
        if (rd8(window_kind) == WINDOW_MESSAGE) {
            set8(window_requests, 0x08);
            set8(text_status, 0x05);
            clear8(text_send_wanted, 0x20);
        }
        u8 bank = rd8(text_bank);
        (void)rd8(AT(bank, text + 1));
        struct r_a16_y16 place = WindowLoadPlace();
        u8 row = HI(place.a), column = LO(place.a);
        out.y = (u8)place.y;
        wr8(window_work_byte, 1);
        wr8(window_left, column);
        wr8(window_right, (u8)(column + rd8(window_columns_left)));
        wr8(window_top, row);
        wr8(window_bottom, (u8)(row + rd8(window_rows_left) + 1));
        inc8(window_columns);
        inc8(window_columns);
    }
    wr8(window_columns_left, rd8(window_columns));
    wr8(window_put_column, rd8(window_left));
    wr8(window_put_row, rd8(window_top));
    out.a = pull_row(true);
    wr8(window_columns_left, rd8(window_columns));
    if (dec8(window_rows_left) != 0) {
        wr8(window_put_column, rd8(window_left));
        wr8(window_put_row, rd8(window_bottom));
        out.a = pull_row(false);
        inc8(window_top);
        dec8(window_bottom);
        if (dec8(window_rows_left) != 0) {
            return out;
        }
    }
    wr8(window_tile_buffer, 0);
    move_up(window_tile_buffer + 1, window_tile_buffer, 0x20);
    out.y = LO(window_tile_buffer + 1 + 0x20);
    wr16(window_tile_buffer + 14, 0x00FF);
    wr16(window_tiles_vram, 0x4900);
    wr16(window_tiles_bytes, 0x0020);
    out.a = TextAskScreenUpdate(SEND_TILES);
    inc8(window_close_step);
    wr8(window_columns_left, (u8)(rd8(window_columns) - 2));
    inc8(window_right);
    return out;
}

/* One row of the same tile over the window's whole width, or as many as $A164 says. */
static u16 draw_row(u16 tile)
{
    u16 a;

    do {
        a = WindowPutTile(tile).a;
        inc8(window_put_column);
    } while (dec8(window_columns_left) != 0);
    return a;
}

/*
 * @routine C0:07E0 WindowCloseFlatten
 * WHAT IT DOES: Second step of closing a window: the two rows left become plain, without the ornaments.
 * HOW: The upper row with one tile, the lower with the same upside down. A window without a frame (the flag
 * $CFF8, which nothing sets) would take its old background pattern back and go to the last step.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
 */
u16 WindowCloseFlatten(void)
{
    if (rd8(frameless_window_flag) != 0) {
        wr8(window_close_step, 4);
        u8 skin = rd8(window_skin);
        u8 pattern = rd8(nmi_jump_kept);
        wr8(skin_backgrounds + skin, pattern);
        return pattern;
    }
    u8 left = rd8(window_left);
    wr8(window_put_column, left);
    wr8(window_put_row, rd8(window_top));
    u8 width = rd8(window_columns);
    wr8(window_columns_left, width);
    draw_row(TILE_CORNER);
    wr8(window_columns_left, width);
    wr8(window_put_column, left);
    inc8(window_put_row);
    u16 a = draw_row(TILE_CORNER | FLIP_Y);
    inc8(window_close_step);
    wr8(window_columns_left, (u8)(rd8(window_columns) - 2));
    return a;
}

/*
 * @routine C0:0844 WindowCloseShrinkSides
 * WHAT IT DOES: Third step of closing a window: each frame two columns go on the left and two on the right.
 * HOW: Left, right, left, right; as soon as the count of columns runs out the next step's turn has come.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
 */
u16 WindowCloseShrinkSides(void)
{
    u16 a = 0;

    for (int pair = 0; pair < 2; pair++) {
        wr8(window_put_column, rd8(window_left));
        wr8(window_put_row, rd8(window_top));
        a = WindowPullLeftColumn();
        inc8(window_left);
        if (dec8(window_columns_left) == 0) {
            inc8(window_close_step);
            return a;
        }
        wr8(window_put_column, rd8(window_right));
        dec8(window_put_row);
        a = WindowPullRightColumn();
        dec8(window_right);
        if (dec8(window_columns_left) == 0) {
            inc8(window_close_step);
            return a;
        }
    }
    return a;
}

/*
 * @routine C0:089E WindowCloseSquare
 * WHAT IT DOES: Fourth step of closing a window: takes away the last square of four tiles.
 * HOW: Four empty tiles, round the square.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
 */
u16 WindowCloseSquare(void)
{
    wr8(window_put_column, rd8(window_left));
    wr8(window_put_row, rd8(window_top));
    WindowPutEmptyTile();
    inc8(window_put_row);
    WindowPutEmptyTile();
    inc8(window_put_column);
    WindowPutEmptyTile();
    dec8(window_put_row);
    u16 a = WindowPutEmptyTile().a;
    inc8(window_close_step);
    return a;
}

/*
 * @routine C0:08C3 WindowCloseEnd
 * WHAT IT DOES: Last step of closing a window: the text goes on behind the order, with no window.
 * HOW: The top of the window map is cleared, unless it was the money window. The text pointer moves on
 * unless it was put aside, the text is marked as closed, and if this was the money window it counts as
 * gone and the turn goes back to the window of the text.
 * WAITS: no.
 * Entry: A (its high byte) and Y. Exit: A (its high byte) and Y, 0 if the map was cleared.
 */
struct r_a16_y8 WindowCloseEnd(u16 a, u8 y)
{
    if (rd8(window_kind) != WINDOW_MONEY) {
        for (u32 i = 0; i < 0x2C; i++) {
            wr8(window_map + i, 0);
        }
        y = 0;
    }
    wr8(window_close_step, 0);
    wr8(window_work_byte, 0);
    wr8(text_command, 0);
    if (!(rd8(text_status) & TEXT_KEPT)) {
        a = inc16(text_pointer);
    }
    set8(text_state, 0x80);
    if (rd8(window_kind) == WINDOW_MONEY) {
        clear8(money_window_open, 0x01);
    }
    return TextGoBackToPlace(a, y);
}

/*
 * @routine C0:0B1D WindowPullRightColumn
 * WHAT IT DOES: Takes away the last column of a closing window: its two tiles move one column to the left.
 * HOW: The old place gets an empty tile and hands back the one that stood there.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
 */
u16 WindowPullRightColumn(void)
{
    u16 tile = WindowPutEmptyTile().x;
    dec8(window_put_column);
    WindowPutTile(tile);
    inc8(window_put_column);
    inc8(window_put_row);
    tile = WindowPutEmptyTile().x;
    dec8(window_put_column);
    return WindowPutTile(tile).a;
}

/*
 * @routine C0:0B36 WindowPullLeftColumn
 * WHAT IT DOES: Takes away the first column of a closing window: its two tiles move one column to the right.
 * HOW: As for the last column, the other way.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
 */
u16 WindowPullLeftColumn(void)
{
    u16 tile = WindowPutEmptyTile().x;
    inc8(window_put_column);
    WindowPutTile(tile);
    dec8(window_put_column);
    inc8(window_put_row);
    tile = WindowPutEmptyTile().x;
    inc8(window_put_column);
    return WindowPutTile(tile).a;
}
