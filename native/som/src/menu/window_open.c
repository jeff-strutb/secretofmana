/* window_open.c: opening a window, a step a frame: a small square, its growth to the sides, then up and down; its colours. */
#include "menu/text_inside.h"
#include "menu/window.h"
#include "plus/plus.h"
#include "video/video.h"

enum { STEP_START, STEP_SQUARE, STEP_GROW_SIDES, STEP_FRAME_ROWS, STEP_GROW_ROWS, STEP_END };

/* The frame's first and last column stand outside the size. */
enum { TWO_SIDES = 2 };

u16 WindowPaletteColour(int skin, bool background, int colour)
{
    enum { COLOURS = 3 };
    int palette = background ? data.skin_background_palette[skin] : data.skin_frame_palette[skin];

    return data.window_palettes[palette * COLOURS + colour];
}

/*
 * @routine C0:0DFC WindowLoadPalette
 */
void WindowLoadPalette(u16 colours[3], bool background)
{
    u16 main_colour = g.skin_main_colour[g.window_skin];

    for (int i = 0; i < 3; i++)
        colours[i] = WindowPaletteColour(g.window_skin, background, i);
    g.screen_palettes[2] = main_colour;
    g.screen_palettes[10] = main_colour;
}

/*
 * @routine C0:0968 WindowLoadColours
 * HOW: Three palettes of four, of which the first colour is the screen's: the frame, the background, and the frame's once more for
 * the letters, with its last colour made violet.
 */
void WindowLoadColours(void)
{
    enum { VIOLET = 0x7C1F };

    WindowLoadPalette(&g.screen_palettes[1], false);
    WindowLoadPalette(&g.screen_palettes[5], true);
    WindowLoadPalette(&g.screen_palettes[9], false);
    g.screen_palettes[11] = VIOLET;
}

/*
 * @routine C0:09BA WindowLoadTiles
 * WHAT IT DOES: Shows the tiles of the window: the frame's eight, the background's eight, and one with its lowest row filled.
 */
static void load_tiles(void)
{
    enum { TILE_BYTES = 16, SKIN_TILES = 8 };
    static const u8 low_line[TILE_BYTES] = { [14] = 0xFF };

    video_tiles(TILES_TEXT, TILE_FRAME, data.skin_frame_tiles + g.window_skin * SKIN_TILES * TILE_BYTES, SKIN_TILES);
    video_tiles(TILES_TEXT, TILE_INSIDE, WindowFindPattern(), SKIN_TILES);
    video_tiles(TILES_TEXT, TILE_CORNER, low_line, 1);
}

bool WindowHasNoFrame(void) { return g.event_flags[FLAG_FRAMELESS_WINDOW_FLAG] != 0 || text.plain; }

/* A window without a frame, as the event flag or the player wants it: it is open at once, and has the background pattern 4 as long. */
static void open_without_frame(void)
{
    enum { PLAIN_PATTERN = 4 };
    u8 *pattern = &g.skin_backgrounds[g.window_skin];

    text.pattern_kept = *pattern;
    *pattern = PLAIN_PATTERN;
    text.open_step = STEP_END;
    WindowLoadPlace();
}

/*
 * @routine C0:090F WindowOpenStart
 * WHAT IT DOES: The window's tiles and colours. A message's window gets its colours later, with its letters.
 */
static void open_start(void)
{
    load_tiles();
    if (text.kind != WINDOW_MESSAGE)
        WindowLoadColours();
    g.text_status = (TextStatus){ .runs = true, .tiles = true, .update = true };
    text.open_step = STEP_SQUARE;
    text.plain = plus(PLUS_NO_TEXT_BOXES);
    if (WindowHasNoFrame())
        open_without_frame();
    TextAskScreenUpdate((TextStatus){ .window_open = true });
}

/*
 * @routine C0:0A34 WindowOpenSquare
 * WHAT IT DOES: A square of four corners in the middle. A message's window does not grow to the sides: it gets its frame at once.
 * In a "New Game +" nothing is seen before the frame has its ornaments, here and while it grows to the sides.
 */
static void open_square(void)
{
    RowColumn place = WindowLoadPlace();

    text.top = place.row;
    text.left = place.column;
    text.bottom = place.row + 1;
    text.right = place.column + 1;
    if (!plus(PLUS_FANCY_TEXT_BOX_TRANSITIONS)) {
        WindowPutTile(text.top, text.left, TILE_CORNER);
        WindowPutTile(text.bottom, text.left, TILE_CORNER | TILE_FLIP_Y);
        WindowPutTile(text.top, text.right, TILE_CORNER | TILE_FLIP_X);
        WindowPutTile(text.bottom, text.right, TILE_CORNER | TILE_FLIP_X | TILE_FLIP_Y);
    }
    text.open_step = STEP_GROW_SIDES;
    if (text.kind == WINDOW_MESSAGE) {
        text.open_step = STEP_FRAME_ROWS;
        text.top = text.top_row;
        text.left = text.left_column - 1;
    }
}

/* Two columns more on one side; true when the window is as wide as it gets. */
static bool grow_side(int *edge, int way)
{
    for (int i = 0; i < 2; i++) {
        if (!plus(PLUS_FANCY_TEXT_BOX_TRANSITIONS)) {
            WindowPutTile(text.top, *edge, TILE_CORNER);
            WindowPutTile(text.top + 1, *edge, TILE_CORNER | TILE_FLIP_Y);
        }
        *edge += way;
        text.columns_left--;
        if (text.columns_left == 0)
            return true;
    }
    return false;
}

/*
 * @routine C0:0A8D WindowOpenGrowSides
 */
static void open_grow_sides(void)
{
    if (grow_side(&text.left, -1) || grow_side(&text.right, 1))
        text.open_step = STEP_FRAME_ROWS;
}

/* One row of the frame, from the skin's list of tiles: the left half as it stands, the right half back through the list and
   mirrored. An odd length has one tile in the middle. */
static void draw_frame_row(int row, u16 flip)
{
    enum { SKIN_ENTRIES = 15 };
    const u16le *entry = data.skin_frame_row + g.window_skin * SKIN_ENTRIES;
    int length = text.columns + TWO_SIDES;

    for (int i = 0; i < length; i++) {
        bool in_left_half = i < (length + 1) / 2;
        u16 tile = in_left_half ? entry[i] : entry[length - 1 - i] ^ TILE_FLIP_X;

        WindowPutTile(row, text.left + i, tile ^ flip);
    }
}

/*
 * @routine C0:0B4F WindowOpenFrameRows
 * WHAT IT DOES: The top and the bottom row get the ornaments of the skin.
 */
static void open_frame_rows(void)
{
    draw_frame_row(text.top, 0);
    draw_frame_row(text.top + 1, TILE_FLIP_Y);
    text.side_tile = 0;
    text.open_step = STEP_GROW_ROWS;
}

/* A new tile in a row of the frame; what stood there moves on to the next row out. */
static void push_tile(int row, int out, int column, u16 tile)
{
    u16 before = WindowPutTile(row, column, tile);

    WindowPutTile(row + out, column, before);
}

/* Moves one row of the frame outwards; between the sides the window's inside comes in its place. */
static void push_row(int *row, int out, u16 side)
{
    int last = text.left + text.columns + 1;

    push_tile(*row, out, text.left, side);
    for (int column = text.left + 1; column < last; column++)
        push_tile(*row, out, column, TILE_INSIDE);
    push_tile(*row, out, last, side ^ TILE_FLIP_X);
    *row += out;
}

/*
 * @routine C0:0C2A WindowOpenGrowRows
 * WHAT IT DOES: The top row moves one up and the bottom row one down, until all rows of the inside are there.
 */
static void open_grow_rows(void)
{
    enum { SKIN_ENTRIES = 4 };
    u16 side = data.skin_frame_side[g.window_skin * SKIN_ENTRIES + text.side_tile];

    push_row(&text.top, -1, side);
    text.rows_left--;
    if (text.rows_left != 0) {
        push_row(&text.bottom, 1, side ^ TILE_FLIP_Y);
        text.rows_left--;
    }
    if (text.rows_left == 0)
        text.open_step = STEP_END;
    text.side_tile++;
}

/*
 * @routine C0:0D51 WindowOpenEnd
 * WHAT IT DOES: The text goes on behind the order, or the text's own window has its turn again.
 */
void WindowOpenEnd(void)
{
    text.open_step = STEP_START;
    if (text.kind != WINDOW_MONEY)
        text.talk_open = true;
    TextStartPage();
    text.order = 0;
    text.state.line_full = false;
    text.message_holds = false;
    if (!text.state.opens_unasked)
        g.text_pointer++;
    text.state.opens_unasked = false;
    TextGoBackToPlace();
}

static void open_step(void)
{
    switch (text.open_step) {
    case STEP_START:
        open_start();
        break;
    case STEP_SQUARE:
        open_square();
        break;
    case STEP_GROW_SIDES:
        open_grow_sides();
        break;
    case STEP_FRAME_ROWS:
        open_frame_rows();
        break;
    case STEP_GROW_ROWS:
        open_grow_rows();
        break;
    case STEP_END:
        WindowOpenEnd();
        break;
    }
}

/*
 * @routine C0:0229 TextOrderOpenWindow
 * WHAT IT DOES: The order that opens the window. In the flight there is no layer for it: it is made of sprites.
 */
void TextOrderOpenWindow(void)
{
    if (g.text_mode != TEXT_OF_SPRITES) {
        open_step();
        return;
    }
    text.clears_inside = false;
    WindowFlightOpenStep();
    TextAskScreenUpdate((TextStatus){ .window_open = true });
}
