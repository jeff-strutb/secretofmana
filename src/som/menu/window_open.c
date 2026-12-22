/* Opening a window, a step a frame: a small square, its growth to the sides, then up and down. */
#include "som.h"

enum { WINDOW_TALK, WINDOW_MESSAGE };
enum {
    FLIGHT_SCREEN = 7,          /* the background mode of the flight over the world */
    /* tiles of the window map, and the bits that turn them over */
    TILE_INSIDE = 0x0118, TILE_CORNER = 0x0120, FLIP_X = 0x4000, FLIP_Y = 0x8000,
    /* parts for the screen update */
    SEND_COLOURS = 0x20
};

/* Half of a number of tiles, rounded up: how many pairs of columns, or tiles of a left half, there are. */
static u8 half_up(u8 n)
{
    return (u8)((n >> 1) + (n & 1));
}

/*
 * @routine C0:0229 TextOrderOpenWindow
 * WHAT IT DOES: Text order $50: opens the window, one step a frame.
 * HOW: The step in $A15C picks the routine. In the flight there is no layer for the text, so another table
 * of steps draws the window as sprites; there the window is always one of the two that are not the talk
 * window. The original also reads the byte behind the order and makes no use of it.
 * WAITS: no.
 * Entry: Y the text pointer. Exit: A (its high byte) and Y as the step leaves them.
 */
struct r_a16_y8 TextOrderOpenWindow(u16 text)
{
    u8 bank = rd8(text_bank);
    (void)rd8(AT(bank, text + 1));
    u8 step = (u8)(rd8(window_open_step) << 1);
    if (rd8(text_mode) != FLIGHT_SCREEN) {
        return WindowOpenStepTable(step, (u8)text);
    }
    if (rd8(window_kind) == WINDOW_TALK) {
        wr8(window_kind, WINDOW_MESSAGE);
    }
    wr8(window_clears_inside, 0);
    struct r_a16_y8 out;
    out.y = WindowOpenFlightStepTable(step, (u8)text);
    out.a = TextAskScreenUpdate(SEND_COLOURS);
    return out;
}

/*
 * @routine C0:090F WindowOpenStart
 * WHAT IT DOES: First step of opening a window: its tiles, its colours and the flags.
 * HOW: Clears the tile buffer, loads the frame and background tiles, and the colours unless it is the
 * message window, which gets them later. With the flag $CFF8 (nothing sets it) the background would become
 * pattern 4 for as long as the window is open and the drawing of the frame would be left out.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) and Y, as the last loading leaves it.
 */
struct r_a16_y8 WindowOpenStart(void)
{
    struct r_a16_y8 out;

    wr8(status_level_shown, 2);
    wr16(staff_roll_put_at, PTR(window_map));
    wr8(window_tile_buffer, 0);
    move_up(window_tile_buffer + 1, window_tile_buffer, 0x700);
    out.y = WindowLoadTiles();
    if (rd8(window_kind) != WINDOW_MESSAGE) {
        out = WindowLoadColours();
    }
    wr8(text_status, 0x0F);
    inc8(window_open_step);
    if (rd8(frameless_window_flag) != 0) {
        u8 skin = rd8(window_skin);
        wr8(nmi_jump_kept, rd8(skin_backgrounds + skin));
        wr8(skin_backgrounds + skin, 4);
        wr8(window_open_step, 5);
        out.y = (u8)WindowLoadPlace().y;
    }
    out.a = TextAskScreenUpdate(SEND_COLOURS);
    return out;
}

/* A palette's place in the table: six bytes each. Twice the number is left in $A173. */
static u16 palette_offset(u8 number)
{
    wr16(menu_scratch, (u16)(number * 2));
    return (u16)(number * 4 + rd16(menu_scratch));
}

/*
 * @routine C0:0968 WindowLoadColours
 * WHAT IT DOES: Loads the colours of the window for the current skin.
 * HOW: The frame's palette, the background's, and the frame's once more for the letters, whose last colour
 * is then made violet.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte), and Y the end of the palette read last.
 */
struct r_a16_y8 WindowLoadColours(void)
{
    enum { VIOLET = 0x7C1F };

    u8 skin = rd8(window_skin);
    u16 frame = palette_offset(rd8(skin_frame_palette + skin));
    WindowLoadPalette(0x00, frame);
    skin = rd8(window_skin);
    u16 background = palette_offset(rd8(skin_background_palette + skin));
    WindowLoadPalette(0x08, background);
    u8 y = WindowLoadPalette(0x10, frame);
    wr16(screen_palettes + 22, VIOLET);
    return (struct r_a16_y8){ VIOLET, y };
}

/* Eight tiles of 16 bytes from the skins' bank to the tile buffer. Hands back the place behind them. */
static u16 copy_skin_tiles(u16 to, u16 from)
{
    wr16(menu_scratch, 8);
    do {
        move_up(AT(0x7E, to), AT(BANK(skin_frame_tiles), from), 16);
        from = (u16)(from + 16);
        to = (u16)(to + 16 + rd16(text_draw_step));
    } while (dec16(menu_scratch) != 0);
    return to;
}

/*
 * @routine C0:09BA WindowLoadTiles
 * WHAT IT DOES: Puts the tiles of the window in the buffer: eight for the frame, eight for the background
 * and a tile with one filled row.
 * HOW: The skin gives the frame, $80 bytes a skin; the pattern chosen for that skin gives the background.
 * Then the place in video memory and the length of the transfer are set.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the low byte of the end of the tiles.
 */
u8 WindowLoadTiles(void)
{
    enum { FRAMES = 0xD080, BACKGROUNDS = 0xD480 };

    wr16(text_draw_step, 0);
    u16 skin = rd16(window_skin) & 0xFF;
    u16 to = copy_skin_tiles(PTR(window_tile_buffer), (u16)(skin * 128 + FRAMES));
    skin = rd8(window_skin);
    u8 pattern = rd8(skin_backgrounds + skin);
    to = copy_skin_tiles(to, (u16)(pattern * 128 + BACKGROUNDS));
    wr16(at_pointer + 14 + to, 0x00FF);
    wr16(window_tiles_vram, 0x4880);
    TextSetSendSize(0x0110);
    return (u8)to;
}

/*
 * @routine C0:0A34 WindowOpenSquare
 * WHAT IT DOES: Second step of opening a window: a square of four corners in the middle.
 * HOW: The place comes from the tables; the edges to the left, right, top and bottom are kept for the next
 * steps. The message window skips the growing and gets its frame at once.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte), and Y as the tables gave it.
 */
struct r_a16_y8 WindowOpenSquare(void)
{
    struct r_a16_y16 place = WindowLoadPlace();
    u8 row = HI(place.a), column = LO(place.a);

    wr8(window_put_column, column);
    wr8(window_left, column);
    wr8(window_right, (u8)(column + 1));
    wr8(window_put_row, row);
    wr8(window_top, row);
    wr8(window_bottom, (u8)(row + 1));
    WindowPutTile(TILE_CORNER);
    inc8(window_put_row);
    WindowPutTile(TILE_CORNER | FLIP_Y);
    dec8(window_put_row);
    inc8(window_put_column);
    WindowPutTile(TILE_CORNER | FLIP_X);
    inc8(window_put_row);
    u16 a = WindowPutTile(TILE_CORNER | FLIP_X | FLIP_Y).a;
    inc8(window_open_step);
    if (rd8(window_kind) == WINDOW_MESSAGE) {
        wr8(window_open_step, 3);
        wr8(window_top, rd8(text_top_row));
        wr8(window_left, (u8)(rd8(text_left_column) - 1));
    }
    return (struct r_a16_y8){ a, (u8)place.y };
}

/*
 * @routine C0:0A8D WindowOpenGrowSides
 * WHAT IT DOES: Third step of opening a window: the frame grows two columns to the left and two to the
 * right each frame.
 * HOW: The first column of a side is drawn from the top down, the second from the bottom up. As soon as the
 * count of columns runs out the next step's turn has come.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
 */
u16 WindowOpenGrowSides(void)
{
    u16 a = 0;

    for (int side = 0; side < 2; side++) {
        u32 edge = side == 0 ? window_left : window_right;
        wr8(window_put_row, rd8(window_top));
        wr8(window_put_column, rd8(edge));
        for (int column = 0; column < 2; column++) {
            if (column == 0) {
                WindowPutTile(TILE_CORNER);
                inc8(window_put_row);
                a = WindowPutTile(TILE_CORNER | FLIP_Y).a;
            } else {
                WindowPutTile(TILE_CORNER | FLIP_Y);
                dec8(window_put_row);
                a = WindowPutTile(TILE_CORNER).a;
            }
            if (side == 0) {
                dec8(window_put_column);
            } else {
                inc8(window_put_column);
            }
            wr8(edge, rd8(window_put_column));
            if (dec8(window_columns_left) == 0) {
                inc8(window_open_step);
                return a;
            }
        }
    }
    return a;
}

/* One row of the frame, from the skin's list of tiles: the left half as it stands, the right half back
   through the list and turned over. $A164 has the length of the left half. */
static struct r_a16_x16 draw_frame_row(u16 list, u8 flip)
{
    u16 a;

    do {
        u16 tile = rd16(skin_frame_row + list);
        list = (u16)(list + 2);
        a = WindowPutTile(tile ^ (u16)(flip << 8)).a;
        inc8(window_put_column);
    } while (dec8(window_columns_left) != 0);

    u8 length = (u8)(rd8(window_columns) + 2);
    wr8(window_columns_left, length >> 1);
    list = (u16)(list - (length & 1 ? 3 : 1));      /* an odd length has one middle tile */
    do {
        u8 high = rd8(skin_frame_row + list) ^ flip ^ 0x40;
        list--;
        u8 low = rd8(skin_frame_row + list);
        list--;
        a = WindowPutTile(W(high, low)).a;
        inc8(window_put_column);
    } while (dec8(window_columns_left) != 0);
    return (struct r_a16_x16){ a, list };
}

/*
 * @routine C0:0B4F WindowOpenFrameRows
 * WHAT IT DOES: Fourth step of opening a window: the top and bottom rows get the ornaments of the skin.
 * HOW: The skin has a list of tiles for the left half of a row, 30 bytes a skin. The right half is the same
 * list backwards and mirrored, the bottom row the top one upside down.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte), and Y the place in the list where the drawing ended.
 */
struct r_a16_y8 WindowOpenFrameRows(void)
{
    wr8(window_put_column, rd8(window_left));
    wr8(window_put_row, rd8(window_top));
    wr8(window_columns_left, half_up((u8)(rd8(window_columns) + 2)));
    u8 skin = rd8(window_skin);
    wr16(menu_scratch, (u16)(skin * 2));
    u16 list = (u16)(skin * 32 - rd16(menu_scratch));
    draw_frame_row(list, 0);
    wr8(window_columns_left, half_up((u8)(rd8(window_columns) + 2)));
    inc8(window_put_row);
    wr8(window_put_column, rd8(window_left));
    struct r_a16_x16 end = draw_frame_row(list, 0x80);
    wr8(menu_count_inner, 0);
    wr8(menu_count_inner + 1, 0);
    inc8(window_open_step);
    return (struct r_a16_y8){ end.a, (u8)end.x };
}

/* A new tile on the frame's row; what stood there moves on to the next row out. */
static u16 push_tile(u16 tile, bool up)
{
    u16 before = WindowPutTile(tile).x;
    if (up) {
        dec8(window_put_row);
    } else {
        inc8(window_put_row);
    }
    return WindowPutTile(before).a;
}

/* One column on, and back to the row where the new tiles go. */
static void next_column(bool up)
{
    inc8(window_put_column);
    if (up) {
        inc8(window_put_row);
    } else {
        dec8(window_put_row);
    }
}

/* Moves one row of the frame outwards: a side tile, the inside in pairs of tiles, the other side tile. */
static u16 push_row(u16 side_tile, bool up)
{
    push_tile(side_tile, up);
    next_column(up);
    do {
        push_tile(TILE_INSIDE, up);
        next_column(up);
        if (!(rd8(window_columns_left) == 1 && rd8(window_columns) & 1)) {
            push_tile(TILE_INSIDE, up);
            next_column(up);
        }
    } while (dec8(window_columns_left) != 0);
    return push_tile(side_tile ^ FLIP_X, up);
}

/*
 * @routine C0:0C2A WindowOpenGrowRows
 * WHAT IT DOES: Fifth step of opening a window: the top row moves one tile up and the bottom row one tile
 * down each frame, with the inside of the window between them.
 * HOW: Each new tile takes the place of a tile of the frame, which is drawn again one row further out. The
 * side tiles come from the skin's list, one more each frame, and the lower half uses them upside down.
 * When no row is left the next step's turn has come. An odd number of rows would run out after the top
 * row; the original then leaves a word on the stack and returns to a wrong address, but every window has
 * an even number.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) as the last tile leaves it.
 */
u16 WindowOpenGrowRows(void)
{
    wr8(window_columns_left, half_up(rd8(window_columns)));
    wr8(window_put_column, rd8(window_left));
    wr8(window_put_row, rd8(window_top));
    u8 skin = rd8(window_skin);
    u16 entry = (u16)(skin * 8 + rd16(menu_count_inner));
    u8 side_low = rd8(skin_frame_side + entry);
    entry++;
    u16 side_tile = W(rd8(skin_frame_side + entry), side_low);
    u16 a = push_row(side_tile, true);
    wr8(window_top, rd8(window_put_row));
    u8 rows_left = dec8(window_rows_left);
    if (rows_left != 0) {
        wr8(window_columns_left, half_up(rd8(window_columns)));
        wr8(window_put_row, rd8(window_bottom));
        wr8(window_put_column, rd8(window_left));
        a = push_row(side_tile ^ FLIP_Y, false);
        wr8(window_bottom, rd8(window_put_row));
        rows_left = dec8(window_rows_left);
    }
    if (rows_left == 0) {
        inc8(window_open_step);
    }
    inc8(menu_count_inner);
    inc8(menu_count_inner);
    return a;
}

/*
 * @routine C0:0D51 WindowOpenEnd
 * WHAT IT DOES: Last step of opening a window: the text goes on behind the order.
 * HOW: The writing starts at the top left, the flags of the opening are taken back, the text pointer moves
 * on by one and, if this was the money window, the turn goes back to the window of the text.
 * WAITS: no.
 * Entry: Y, handed through. Exit: A (its high byte) and Y.
 */
struct r_a16_y8 WindowOpenEnd(u8 y)
{
    wr8(window_open_step, 0);
    TextStartPage();
    wr8(text_command, 0);
    clear8(text_state, 0x05);
    clear8(message_text_flags, 0x03);
    u16 text = inc16(text_pointer);
    return TextGoBackToPlace(text, y);
}

/*
 * @routine C0:0DFC WindowLoadPalette
 * WHAT IT DOES: Puts one palette of three colours in the copy of the colour memory.
 * HOW: Six bytes behind the first colour, which stays. Then the skin's main colour goes over the second
 * colour of the frame and of the letters.
 * WAITS: no.
 * Entry: X the place among the colours, Y the place in the palette table. Exit: Y the end of the palette.
 */
u8 WindowLoadPalette(u16 to, u16 from)
{
    for (int i = 0; i < 6; i++) {
        wr8(PTR(staff_roll_palette) + (u32)to, rd8(window_palettes + from));
        to++;
        from++;
    }
    u16 skin = rd16(window_skin) & 0xFF;
    u16 colour = rd16(skin_main_colour + 2 * skin);
    wr16(staff_roll_palette + 2, colour);
    wr16(screen_palettes + 20, colour);
    return (u8)from;
}
