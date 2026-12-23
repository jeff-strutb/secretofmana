/* window_flight.c: the text's window during the flight, where there is no layer for text: it is made of sprite tiles. */
#include "menu/text_inside.h"
#include "menu/window.h"
#include "video/video.h"

/*
 * The window is drawn in eight steps: four strips of its left half, from the top down, then four of the right half. The first
 * and the last strip of a half hold the frame's rows, the two between them the inside. When only the inside is emptied there are
 * two strips a half.
 */
enum { STEP_START, STEP_FIRST_STRIP, STEP_FIRST_RIGHT_STRIP = 5, STEP_PAUSE = 9 };
enum { STEP_CLEAR_FIRST_RIGHT_STRIP = 3, STEP_CLEAR_END = 5 };

enum { STRIP_TILES = 16, TILE_ROWS = 8 };

/* A strip on its way: tiles of 16 colours, two rows of eight in the set of the sprites' tiles. */
typedef struct Strip {
    int count;
    u8 tile[STRIP_TILES][32];
} Strip;

static bool in_right_half(void)
{
    return text.open_step >= (text.clears_inside ? STEP_CLEAR_FIRST_RIGHT_STRIP : STEP_FIRST_RIGHT_STRIP);
}

/*
 * @routine C0:0E2A WindowMirrorByte
 * WHAT IT DOES: Turns a row of eight dots round.
 */
static u8 mirrored(u8 dots)
{
    u8 turned = 0;

    for (int i = 0; i < 8; i++, dots >>= 1)
        turned = (u8)(turned << 1 | (dots & 1));
    return turned;
}

/*
 * @routine C0:04D0 WindowFlightTile
 * @routine C0:04E2 WindowFlightTilePlain
 * @routine C0:0515 WindowFlightTileUpsideDown
 * @routine C0:054D WindowFlightTileMirrored
 * @routine C0:0583 WindowFlightTileTurned
 * WHAT IT DOES: Adds a tile of 4 colours to the strip, turned as `flips` says.
 * HOW: The frame has the upper colours of the palette, with every dot that is not empty in the third plane, and the background the lower
 * ones.
 */
static void add_tile(Strip *strip, const u8 *picture, u16 flips, bool background)
{
    u8 *to;

    if (strip->count >= STRIP_TILES)
        TextFail("a strip of the flight's window has too many tiles:", strip->count + 1);
    to = strip->tile[strip->count++];
    for (int row = 0; row < TILE_ROWS; row++) {
        int from = flips & TILE_FLIP_Y ? TILE_ROWS - 1 - row : row;
        u8 first = picture[from * 2], second = picture[from * 2 + 1];

        if (flips & TILE_FLIP_X) {
            first = mirrored(first);
            second = mirrored(second);
        }
        to[row * 2] = first;
        to[row * 2 + 1] = second;
        to[16 + row * 2] = background ? 0 : first | second;
        to[16 + row * 2 + 1] = 0;
    }
}

/*
 * @routine C0:0435 WindowFlightEmptyTile
 */
static void add_empty_tile(Strip *strip)
{
    static const u8 empty[16];

    add_tile(strip, empty, 0, true);
}

/*
 * @routine C0:0478 WindowFlightFrameTiles
 * WHAT IT DOES: Adds a tile of the frame, given as its word in the window's map. The right half is mirrored.
 */
static void add_frame_tile(Strip *strip, u16 entry, u16 flips)
{
    enum { SKIN_TILES = 8, TILE_BYTES = 16 };
    int tile = (entry & 0xFF) - (TILE_FRAME & 0xFF);

    if (in_right_half())
        flips ^= TILE_FLIP_X;
    add_tile(strip, data.skin_frame_tiles + (g.window_skin * SKIN_TILES + tile) * TILE_BYTES, entry ^ flips, false);
}

/*
 * @routine C0:0413 WindowFlightSideTile
 */
static void add_side_tile(Strip *strip)
{
    enum { SKIN_ENTRIES = 4 };

    add_frame_tile(strip, data.skin_frame_side[g.window_skin * SKIN_ENTRIES], 0);
}

/* Half of the window's columns, rounded up. */
static int half_width(void) { return (text.columns + 1) / 2; }

/* The strip's second row of tiles lies three rows of the sprites' tiles behind the first and half a row further on. */
static void show_strip(const Strip *strip, ScreenPlace place)
{
    enum { ROW_TILES = 8, ROWS_APART = 24 };

    video_send(place, strip->tile, ROW_TILES);
    place.at += ROWS_APART;
    video_send(place, strip->tile[ROW_TILES], ROW_TILES);
    TextAskScreenUpdate((TextStatus){ .runs = true, .tiles = true, .update = true });
    text.open_step++;
}

/*
 * @routine C0:0261 WindowFlightStart
 * @routine C0:05C3 WindowFlightLoadColours
 * WHAT IT DOES: The window's size, and its colours in the last two palettes of the sprites.
 */
static void start(void)
{
    enum { FRAME = 113, BACKGROUND = 117 };

    WindowLoadPlace();
    WindowLoadPalette(&g.sprite_palettes[FRAME], false);
    WindowLoadPalette(&g.sprite_palettes[BACKGROUND], true);
    g.sprite_palettes[FRAME + 1] = g.skin_main_colour[g.window_skin];
    TextAskScreenUpdate((TextStatus){ .runs = true, .map_changed = true });
    text.closing = false;
    text.open_step++;
}

/*
 * @routine C0:02BD WindowFlightFrameRow
 * WHAT IT DOES: One half of the frame's top or bottom row, with an empty tile at its outer end.
 * HOW: The skin's list is read forwards for the left half and backwards for the right; the bottom row is upside down.
 */
static void draw_frame_row(bool bottom)
{
    enum { SKIN_ENTRIES = 15 };
    const u16le *entry = data.skin_frame_row + g.window_skin * SKIN_ENTRIES;
    int length = half_width() + 1;
    bool right = in_right_half();
    Strip strip = { 0 };

    if (!right)
        add_empty_tile(&strip);
    for (int i = 0; i < length; i++)
        add_frame_tile(&strip, entry[right ? length - 1 - i : i], bottom ? TILE_FLIP_Y : 0);
    if (right)
        add_empty_tile(&strip);
    show_strip(&strip, data.flight_strip_places[text.open_step - STEP_FIRST_STRIP]);
}

/*
 * @routine C0:0348 WindowFlightInside
 * @routine C0:044C WindowFlightBackground
 * WHAT IT DOES: One half of two rows of the inside, the background's first tile all along, with the side of the frame.
 */
static void draw_inside(void)
{
    const u8 *pattern = WindowFindPattern();
    const ScreenPlace *places = text.clears_inside ? data.flight_clear_places : data.flight_strip_places;
    bool right = in_right_half();
    Strip strip = { 0 };

    if (!right) {
        add_empty_tile(&strip);
        add_side_tile(&strip);
    }
    for (int i = half_width(); i > 0; i--)
        add_tile(&strip, pattern, 0, true);
    if (right) {
        add_side_tile(&strip);
        add_empty_tile(&strip);
    }
    show_strip(&strip, places[text.open_step - STEP_FIRST_STRIP]);
}

/*
 * @routine C0:040F WindowFlightPause
 * WHAT IT DOES: Opens the window, a step a frame; the last but one lets a frame go by.
 */
void WindowFlightOpenStep(void)
{
    switch (text.open_step) {
    case STEP_START:
        start();
        break;
    case STEP_FIRST_STRIP:
    case STEP_FIRST_RIGHT_STRIP:
        draw_frame_row(false);
        break;
    case STEP_FIRST_STRIP + 1:
    case STEP_FIRST_STRIP + 2:
    case STEP_FIRST_RIGHT_STRIP + 1:
    case STEP_FIRST_RIGHT_STRIP + 2:
        draw_inside();
        break;
    case STEP_FIRST_STRIP + 3:
    case STEP_FIRST_RIGHT_STRIP + 3:
        draw_frame_row(true);
        break;
    case STEP_PAUSE:
        text.open_step++;
        break;
    default:
        WindowOpenEnd();
        break;
    }
}

/* Empties the inside, for a new page. */
void WindowFlightClearStep(void)
{
    if (text.open_step == STEP_START)
        start();
    else if (text.open_step < STEP_CLEAR_END)
        draw_inside();
    else
        WindowClearEnd();
}

/*
 * @routine C0:06DA WindowCloseFlight
 * WHAT IT DOES: Closes the window: the actor that shows it stops, and in the next frame the text goes on.
 */
void WindowFlightCloseStep(void)
{
    if (text.close_step == 0) {
        text.owner->state = 0;
        text.close_step++;
    } else {
        WindowCloseEnd();
    }
}
