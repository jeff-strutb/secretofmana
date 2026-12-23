/* window_draw.c: the windows and fixed pictures of the menu screens, laid out from a list of the data. */
#include "menu/window.h"

#include "input/told.h"
#include "menu/menu_screens.h"
#include "menu/text_inside.h"

enum { ROW = 32 };                              /* cells of g.menu_tilemap */

/* Tile words of a window's frame. */
enum { FRAME_CORNER = 0x2020, FRAME_SIDE = 0x2022, FRAME_EDGE = 0x2024 };

static void put(int cell, u16 tile)
{
    if (cell < 0 || cell >= COUNT(g.menu_tilemap))
        TextFail("a menu's window or picture leaves the map at cell", cell);
    g.menu_tilemap[cell] = tile;
}

/*
 * @routine C0:2596 WindowDrawEdge
 * @routine C0:2556 WindowDrawTop
 * @routine C0:2576 WindowDrawBottom
 * WHAT IT DOES: Draws a window's top edge, or upside down its bottom edge.
 */
static void draw_edge(int cell, int columns, u16 flip)
{
    put(cell++, FRAME_CORNER | flip);
    for (; columns > 0; columns--)
        put(cell++, FRAME_EDGE | flip);
    put(cell, FRAME_CORNER | TILE_FLIP_X | flip);
}

/*
 * @routine C0:2533 WindowFillInside
 * WHAT IT DOES: Fills two rows of a window's inside, a line of text, with the next tiles: they were made in order, the upper and
 * the lower one of each cell.
 */
static void fill_inside(int cell, int columns)
{
    enum { IN_FRONT = 0x2000, WIDE = 2 };

    for (; columns > 0; columns--, cell++) {
        put(cell, g.menu_next_tile);
        put(cell + ROW, g.menu_next_tile + WIDE);
        g.menu_next_tile += 2 * WIDE;
    }
    g.menu_next_tile |= IN_FRONT;
}

/*
 * @routine C0:24E3 WindowDrawInside
 * @routine C0:2523 WindowSkipInside
 * WHAT IT DOES: Draws two rows of a window between its edges; the inside may be left alone.
 */
static void draw_two_rows(int cell, int columns)
{
    for (int i = 0; i < 2; i++) {
        put(cell + i * ROW, FRAME_SIDE);
        put(cell + i * ROW + 1 + columns, FRAME_SIDE | TILE_FLIP_X);
    }
    if (!g.menu_keep_inside)
        fill_inside(cell + 1, columns);
}

/* A window the cursor can stand on is noted. */
static void note_choice(int cell, int rows, int columns)
{
    if (g.menu_choice_count >= COUNT(g.choice_windows))
        TextFail("a menu screen has too many windows for the cursor:", g.menu_choice_count + 1);
    g.choice_windows[g.menu_choice_count].cell = (u16)cell;
    g.choice_windows[g.menu_choice_count].rows = (u8)rows;
    g.choice_windows[g.menu_choice_count].columns = (u8)columns;
    g.menu_choice_count++;
    g.menu_next_is_choice = false;
}

/*
 * @routine C0:248F WindowDraw
 * WHAT IT DOES: Draws one window, frame and inside.
 */
static void draw_window(int cell, int rows, int columns)
{
    if (g.menu_next_is_choice)
        note_choice(cell, rows, columns);
    draw_edge(cell, columns, 0);
    cell += ROW;
    for (; rows > 0; rows -= 2, cell += 2 * ROW)
        draw_two_rows(cell, columns);
    draw_edge(cell, columns, TILE_FLIP_Y);
    g.menu_grid_lit = false;
}

/*
 * @routine C0:272B WindowDrawPiece
 */
void WindowDrawPiece(int cell, MenuPiece piece, u8 attributes)
{
    const u8 *picture = data_at(SET_MENU_LAYOUTS, data.menu_pieces[piece]);
    int columns = picture[0], rows = picture[1];
    const u16le *tile = (const u16le *)(picture + 2);

    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++)
            put(cell + row * ROW + column, (u16)(*tile++ | attributes << 8));
    }
}

/*
 * @routine C0:2697 WindowPieceSeven
 */
void WindowPieceSeven(void)
{
    WindowDrawPiece(data_u16(data_at(SET_MENU_LAYOUTS, data.menu_pieces[PIECE_SHOULDERS_PLACE])), PIECE_SEVEN, 0);
}

/*
 * @routine C0:2642 WindowPiecePad
 * WHAT IT DOES: Finds the picture of the controller's buttons for the character's player: there are two, turned round against each
 * other.
 * HOW: A slip of the original: a player's bits are compared with the character's number and one, which are 1, 2 and 4 against 1, 2
 * and 3. So the third character's player is never found, nor one who holds the party, and the first picture is shown.
 */
static MenuPiece pad_picture(void)
{
    enum { TURNED = 3 };

    for (int player = 0; player < COUNT(g.player_hero_bits); player++) {
        if (g.player_hero_bits[player] == g.menu_character + 1)
            return g.pad_layouts[player] & TURNED ? PIECE_PAD_TURNED : PIECE_PAD;
    }
    return PIECE_PAD;
}

/*
 * @routine C0:26B3 WindowPieceBoard
 * @routine C0:26FC WindowBoardSquare
 * WHAT IT DOES: Draws a board of four by four squares in two colours, each of four by four cells; neighbours differ both ways.
 */
static void draw_board(int cell)
{
    enum { CELLS = 16, ONE_COLOUR = 0x3826, OTHER_COLOUR = 0x3C26 };

    for (int row = 0; row < CELLS; row++) {
        for (int column = 0; column < CELLS; column++)
            put(cell + row * ROW + column, (row / 4 + column / 4) % 2 == 0 ? ONE_COLOUR : OTHER_COLOUR);
    }
}

/*
 * @routine C0:2626 WindowPieceTinted
 * @routine C0:266D WindowPieceFour
 * @routine C0:267B WindowPieceFive
 * @routine C0:2689 WindowPieceSix
 * @routine C0:26A5 WindowPieceGauge
 * WHAT IT DOES: Draws what an entry of the list names; returns the next entry.
 */
static const u8 *draw_entry(WindowEntry kind, const u8 *at)
{
    int cell = data_u16(at);

    at += 2;
    switch (kind) {
    case WINDOW_ENTRY_WINDOW:
        draw_window(cell, at[0], at[1]);
        return at + 2;
    case WINDOW_ENTRY_TINTED:
        WindowDrawPiece(cell, PIECE_TINTED, *at);
        return at + 1;
    case WINDOW_ENTRY_PAD:
        WindowDrawPiece(cell, pad_picture(), 0);
        return at;
    case WINDOW_ENTRY_FOUR:
        WindowDrawPiece(cell, PIECE_FOUR, 0);
        return at;
    case WINDOW_ENTRY_FIVE:
        WindowDrawPiece(cell, PIECE_FIVE, 0);
        return at;
    case WINDOW_ENTRY_SIX:
        WindowDrawPiece(cell, PIECE_SIX, 0);
        return at;
    case WINDOW_ENTRY_SEVEN:
        WindowDrawPiece(cell, PIECE_SEVEN, 0);
        return at;
    case WINDOW_ENTRY_GAUGE:
        WindowDrawPiece(cell, PIECE_GAUGE, 0);
        return at;
    case WINDOW_ENTRY_BOARD:
        draw_board(cell);
        return at;
    }
    TextFail("a menu's list has an entry of a kind there is not:", kind);
}

/* The pictures of the console's cross and buttons, but for those the screen for the controller is about. */
static bool is_button(WindowEntry kind)
{
    return kind == WINDOW_ENTRY_PAD || kind == WINDOW_ENTRY_FOUR
        || (kind == WINDOW_ENTRY_TINTED && g.menu_screen != MENU_SCREEN_CONTROLLER_EDIT);
}

/* The entry after it: a cell, and for some a look. */
static const u8 *pass_button(WindowEntry kind, const u8 *at) { return at + (kind == WINDOW_ENTRY_TINTED ? 3 : 2); }

/*
 * @routine C0:2443 WindowDrawList
 * HOW: A player who plays by touch is shown no buttons.
 */
void WindowDrawList(const u8 *entry)
{
    enum { KIND = 0x1F, IS_CHOICE = 0x40, KEEPS_INSIDE = 0x80 };

    for (;;) {
        u8 what = *entry++;

        g.menu_keep_inside = false;
        if (what == 0)
            return;
        if (what & KEEPS_INSIDE) {
            g.menu_keep_inside = true;
            g.menu_letter_grid = true;
        }
        if (what & IS_CHOICE)
            g.menu_next_is_choice = true;
        if (told_flag(g.menu_pad, TOLD_BY_TOUCH) && is_button((WindowEntry)(what & KIND)))
            entry = pass_button((WindowEntry)(what & KIND), entry);
        else
            entry = draw_entry((WindowEntry)(what & KIND), entry);
    }
}
