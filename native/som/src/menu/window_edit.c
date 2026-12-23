/* window_edit.c: the window edit screen: a sample window, its frame, its background and its main colour. */
#include "menu/window_edit.h"

#include "data/data.h"
#include "menu/controller_edit.h"
#include "menu/menu_setup.h"
#include "menu/menu_sprites.h"
#include "menu/menu_text.h"
#include "menu/menu_transfer.h"
#include "menu/text_choice.h"
#include "menu/window_background.h"
#include "system/state.h"
#include "video/video.h"

enum { HELP_WINDOW_EDIT = 2, MAP_COLUMNS = 32, SKINS = 8 };
enum { TILE_BYTES = 16, FRAME_TILES = 8 };
enum { COLOUR_PARTS = 3, PART_BITS = 5, PART_MOST = 0x1F };
enum { TURNED_ACROSS = 0x4000, TURNED_DOWN = 0x8000 };

/* the sample's 18 tiles of double width: the background's two, then the frame's */
enum { SAMPLE_FIRST_TILE = 62, SAMPLE_TILES = (1 + FRAME_TILES) * 2 };

/* the settings as they were when the screen opened */
static KEEP struct {
    u8 skin;
    u16 main_colour[SKINS];
    u8 background[SKINS];
} kept;

/* ---- the sample ---- */

/* A tile word of the skins' frame as the sample has it: the tile of double width, the picture's turning, the sample's colours. */
static u16 sample_word(u16 frame_word)
{
    enum { TURNING_AND_PRIORITY = 0xE000, SAMPLE_LOOK = 0x3800, FRAME_FIRST_TILE = 64 };
    int tile = ((frame_word & 0xFF) - 0x10) * 2 + FRAME_FIRST_TILE;

    return (u16)((tile & 0xFF) | (frame_word & TURNING_AND_PRIORITY) | SAMPLE_LOOK);
}

/*
 * @routine C7:6170 MenuDrawWindowSample
 * WHAT IT DOES: Draws the sample window into the menu's tile map, 15 cells wide and 4 high.
 * HOW: The table has the left half of the frame's top edge; the right half is the same backward and mirrored, the bottom
 * edge the same upside down.
 */
void MenuDrawWindowSample(void)
{
    enum { ROW = 6, COLUMN = 1, CELLS = 15, ROWS = 4, HALF = CELLS / 2, BACKGROUND = 0x3C00 | SAMPLE_FIRST_TILE };
    u16 *top = &g.menu_tilemap[ROW * MAP_COLUMNS + COLUMN];
    u16 *bottom = top + (ROWS - 1) * MAP_COLUMNS;
    u16 *upper = top + MAP_COLUMNS, *lower = upper + MAP_COLUMNS;
    const u16le *edge = &data.skin_frame_row[g.window_skin * 15];
    u16 side = sample_word(data.skin_frame_side[g.window_skin * 4]);

    for (int i = 0; i < CELLS; i++) {
        u16 word = i < HALF ? sample_word(edge[i]) : sample_word(edge[CELLS - 1 - i]) ^ TURNED_ACROSS;

        top[i] = word;
        bottom[i] = word ^ TURNED_DOWN;
    }
    for (int i = 1; i < CELLS - 1; i++) {
        upper[i] = BACKGROUND;
        lower[i] = BACKGROUND;
    }
    upper[0] = side;
    upper[CELLS - 1] = side ^ TURNED_ACROSS;
    lower[0] = side ^ TURNED_DOWN;
    lower[CELLS - 1] = side ^ (TURNED_ACROSS | TURNED_DOWN);
}

/*
 * @routine C7:6125 MenuLoadWindowTiles
 * WHAT IT DOES: Makes and shows the sample's tiles: the first of the background chosen for the skin, and the skin's frame.
 */
static void show_sample_tiles(void)
{
    const u8 *background = WindowFindPattern();
    const u8 *frame = data.skin_frame_tiles + g.window_skin * FRAME_TILES * TILE_BYTES;
    u8 tiles[(1 + FRAME_TILES) * TILE_BYTES];
    u8 wide[SAMPLE_TILES * TILE_BYTES];

    for (int i = 0; i < TILE_BYTES; i++)
        tiles[i] = background[i];
    for (int i = 0; i < FRAME_TILES * TILE_BYTES; i++)
        tiles[TILE_BYTES + i] = frame[i];
    TextWidenFrameTiles(tiles, 1 + FRAME_TILES, wide);
    video_tiles(TILES_MENU, SAMPLE_FIRST_TILE, wide, SAMPLE_TILES);
}

/*
 * @routine C7:60D7 MenuLoadWindowPalettes
 * @routine C7:6106 MenuLoadWindowPalette
 * WHAT IT DOES: Shows the sample's colours: three for the frame, and the skin's main colour for the background.
 * HOW: The original also fetched the two colours beside the main one, but from a wrong place for most skins, as the number of
 * their palette had the last byte read before it for its high half. No background has a dot of either, so it
 * was never seen.
 */
static void show_sample_colours(void)
{
    enum { FRAME_COLOUR = 0x19, MAIN_COLOUR = 0x1E };
    const u16le *palette = &data.window_palettes[data.skin_background_palette[g.window_skin] * 3];
    u16 frame[3] = { palette[0], palette[1], palette[2] };

    g.menu_blink_colour = g.skin_main_colour[g.window_skin];
    video_colours(FRAME_COLOUR, 3, frame);
    video_colours(MAIN_COLOUR, 1, &g.menu_blink_colour);
}

/*
 * @routine C7:60C7 MenuMakeWindowSample
 * WHAT IT DOES: Makes the tiles and the colours of the sample window, and marks that Select has something to undo: also when
 * the screen opens, so that the first Select does not leave it.
 */
static void make_sample(void)
{
    show_sample_tiles();
    show_sample_colours();
    g.menu_setup_changed = true;
}

/* ---- the main colour and its three knobs ---- */

static int colour_part(int part)
{
    return g.skin_main_colour[g.window_skin] >> (part * PART_BITS) & PART_MOST;
}

/*
 * @routine C7:6081 MenuShowColorParts
 * @routine C7:60BA MenuTakeColorPart
 * @routine C7:6057 MenuPlaceColorKnobs
 * WHAT IT DOES: Puts the three knobs, for red, green and blue, where the parts of the skin's main colour are.
 */
static void place_knobs(void)
{
    enum { LEFT = 0xA7, FIRST_LINE = 0x20, LINES_APART = 0x10, KNOB = 0x2020 };

    for (int part = 0; part < COLOUR_PARTS; part++) {
        g.menu_sprites[part] = (Sprite){
            .x = (s16)(LEFT + colour_part(part) * 2),
            .y = (s16)(FIRST_LINE + part * LINES_APART),
            .look = KNOB
        };
    }
}

/*
 * @routine C7:62B8 MenuJoinColorParts
 * WHAT IT DOES: Gives one part of the main colour a new value and shows it, with the cursor's sound.
 */
static void set_colour_part(int part, int value)
{
    u16 *colour = &g.skin_main_colour[g.window_skin];
    int shift = part * PART_BITS;

    *colour = (u16)((*colour & 0x7FFF & ~(PART_MOST << shift)) | value << shift);
    g.menu_blink_colour = *colour;
    place_knobs();
    g.menu_sprites_changed = true;
    MenuSoundCursor();
}

void MenuColorPartSet(int part, int value)
{
    if (value != colour_part(part))
        set_colour_part(part, value);
}

/*
 * @routine C7:6292 MenuColorPartUp
 * WHAT IT DOES: Makes one part of the main colour stronger by a step, up to 31.
 */
void MenuColorPartUp(int part)
{
    if (colour_part(part) < PART_MOST)
        set_colour_part(part, colour_part(part) + 1);
}

/*
 * @routine C7:62A5 MenuColorPartDown
 * WHAT IT DOES: Makes one part of the main colour weaker by a step, down to 0.
 */
void MenuColorPartDown(int part)
{
    if (colour_part(part) > 0)
        set_colour_part(part, colour_part(part) - 1);
}

/* ---- the screen ---- */

/*
 * @routine C7:602B MenuKeepWindowSettings
 * @routine C7:6045 MenuKeepWindowColors
 * WHAT IT DOES: Keeps the window settings as they were when the screen opened.
 */
static void keep_settings(void)
{
    kept.skin = g.window_skin;
    for (int skin = 0; skin < SKINS; skin++) {
        kept.main_colour[skin] = g.skin_main_colour[skin];
        kept.background[skin] = g.skin_backgrounds[skin];
    }
}

/*
 * @routine C7:626A MenuRestoreWindowSettings
 * WHAT IT DOES: Takes back the window settings kept when the screen opened.
 */
void MenuRestoreWindowSettings(void)
{
    g.window_skin = kept.skin;
    for (int skin = 0; skin < SKINS; skin++) {
        g.skin_main_colour[skin] = kept.main_colour[skin];
        g.skin_backgrounds[skin] = kept.background[skin];
    }
}

/*
 * @routine C7:5FFD MenuSetupWindowEdit
 * WHAT IT DOES: Sets up the window edit screen: the sample window and the three knobs of its main colour.
 */
void MenuSetupWindowEdit(void)
{
    g.help_text = HELP_WINDOW_EDIT;
    MenuTakeSetups();
    MenuDrawScreen();                   /* its map has the sample in it: MenuDrawMap */
    make_sample();
    MenuSpritesHideAll();
    place_knobs();
    MenuSendSprites();
    MenuFinishOpen();
    keep_settings();
}

/*
 * @routine C7:6256 MenuRedrawWindowSample
 * WHAT IT DOES: Shows the sample anew after another skin, background or old colour was chosen, with the cursor's
 * sound.
 */
void MenuRedrawWindowSample(void)
{
    MenuDrawWindowSample();
    make_sample();
    place_knobs();
    g.menu_map_changed = true;
    g.menu_sprites_changed = true;
    MenuSoundCursor();
}
