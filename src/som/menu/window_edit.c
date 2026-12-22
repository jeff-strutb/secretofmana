/* The window edit screen: a sample window, its frame, background and main color. */
#include "som.h"

enum {
    HELP_WINDOW_EDIT = 2,
    PATTERNS = 8, COLOR_BYTES = 16,
    /* $A20A */
    SEND_MAP = 0x02, SEND_SPRITES = 0x04,
    /* $A212 */
    COLOR_CHANGED = 0x80,
    COLOR_PARTS = 3, PART_BITS = 5, PART_MOST = 0x1F,
    TILE_BYTES = 16
};

/*
 * @routine C7:5FFD MenuSetupWindowEdit
 * WHAT IT DOES: Sets up the window edit screen.
 * HOW: Puts the pads' setups aside, draws the sample window's map, the screen and the sample's tiles, then
 * the three knobs that show red, green and blue, and keeps the old settings for Select.
 * WAITS: no.
 * Entry: nothing. Exit: Y, 0 from the last copying.
 */
u16 MenuSetupWindowEdit(void)
{
    wr8(help_text, HELP_WINDOW_EDIT);
    MenuTakeSetups();
    MenuDrawWindowSample();
    MenuDrawScreenFar();
    MenuMakeWindowSample();
    MenuSendGaugeTilesFar();
    (void)MenuSpritesHideAllFar();
    MenuShowColorParts();
    MenuPlaceColorKnobs();
    MenuSendSpritesFar();
    MenuFinishOpenFar();
    return MenuKeepWindowSettings();
}

/*
 * @routine C7:602B MenuKeepWindowSettings
 * WHAT IT DOES: Keeps the window settings as they were when the screen opened.
 * HOW: The pattern chosen goes to $A222, the main colors to $A136 and the eight backgrounds to $A223.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the count of the last loop: 0.
 */
u16 MenuKeepWindowSettings(void)
{
    wr8(window_skin_kept, rd8(window_skin));
    MenuKeepWindowColors();
    for (u16 i = 0; i < PATTERNS; i++) {
        wr8(skin_backgrounds_kept + i, rd8(skin_backgrounds + i));
    }
    return 0;
}

/*
 * @routine C7:6045 MenuKeepWindowColors
 * WHAT IT DOES: Keeps the main colors of the eight window patterns.
 * HOW: 16 bytes from $7E:A23E to $7E:A136.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuKeepWindowColors(void)
{
    for (u16 i = 0; i < COLOR_BYTES; i++) {
        wr8(number_digits + i, rd8(skin_main_colour + i));
    }
}

/*
 * @routine C7:6057 MenuPlaceColorKnobs
 * WHAT IT DOES: Puts the three knobs of the color's parts on their lines.
 * HOW: The first three sprites get line, tile $20 and attributes $20; the lines are 16 apart from 32 on.
 * The columns are set where the color is taken apart.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPlaceColorKnobs(void)
{
    enum { FIRST_LINE = 0x20, LINES_APART = 0x10, KNOB_TILE = 0x20, KNOB_ATTRIBUTES = 0x20 };
    u16 at = 1;

    wr8(menu_sprite_x, FIRST_LINE);
    for (int n = 0; n < COLOR_PARTS; n++) {
        u8 line = rd8(menu_sprite_x);
        wr8(window_map + at, line);
        at++;
        wr8(menu_sprite_x, (u8)(line + LINES_APART));
        wr8(window_map + at, KNOB_TILE);
        at++;
        wr8(window_map + at, KNOB_ATTRIBUTES);
        at += 2;
    }
}

/*
 * @routine C7:6081 MenuShowColorParts
 * WHAT IT DOES: Takes the pattern's main color apart and moves the three knobs to match.
 * HOW: Five bits a part, red first; each part gives the column of its sprite.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShowColorParts(void)
{
    u16 pattern = rd16(window_skin) & 0x00FF;
    u16 color = rd16(skin_main_colour + pattern * 2u);
    struct r_a8_x8 knob = MenuTakeColorPart(LO(color), 0);

    wr8(window_map, knob.a);
    color >>= PART_BITS;
    knob = MenuTakeColorPart(LO(color), knob.x);
    wr8(window_map + 4, knob.a);
    color >>= PART_BITS;
    knob = MenuTakeColorPart(LO(color), knob.x);
    wr8(window_map + 8, knob.a);
}

/*
 * @routine C7:60BA MenuTakeColorPart
 * WHAT IT DOES: Stores one part of a color and works out where its knob stands.
 * HOW: The low five bits go to $7E:A1D1 plus the part's number, as a word whose high byte the next part
 * writes over. The column is $A7 and two dots a step.
 * WAITS: no.
 * Entry: the color moved down to the part, the part's number. Exit: the column and the next number.
 */
struct r_a8_x8 MenuTakeColorPart(u8 color, u8 part)
{
    enum { KNOB_LEFT = 0xA7 };
    u8 value = color & PART_MOST;

    wr16(text_return_or_colour + part, value);
    return (struct r_a8_x8){ (u8)(value * 2 + KNOB_LEFT), (u8)(part + 1) };
}

/*
 * @routine C7:60C7 MenuMakeWindowSample
 * WHAT IT DOES: Makes the tiles and the colors of the sample window for the pattern chosen.
 * HOW: Fetches the tiles, doubles their width for the 512 dot picture, fetches the palettes, and marks the
 * color as changed in the menu's state.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMakeWindowSample(void)
{
    MenuLoadWindowTiles();
    TextWidenFrameTilesFar();
    MenuLoadWindowPalettes();
    set8(menu_state, COLOR_CHANGED);
}

/*
 * @routine C7:60D7 MenuLoadWindowPalettes
 * WHAT IT DOES: Fetches the palettes of the sample's background and frame and puts the main color in both.
 * HOW: The palette numbers come from two tables by the pattern. The second number is an 8-bit load over
 * what the first copying left in A, so its high byte is the last byte copied; the original counts on it
 * being 0. The palettes go to $7E:A1A6 and $A1AE; the main color lies at $A1B0 and $A22D.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadWindowPalettes(void)
{
    u16 pattern = rd8(window_skin);
    struct r_a16_y16 copied = MenuLoadWindowPalette(rd8(skin_background_palette + pattern), 0);
    u16 frame_palette = W(HI(copied.a), rd8(skin_frame_palette + pattern));

    (void)MenuLoadWindowPalette(frame_palette, (u16)(copied.y + 2));
    u16 color = rd16(skin_main_colour + pattern * 2u);
    wr16(sample_frame_palette + 2, color);
    wr16(menu_blink_colour, color);
}

/*
 * @routine C7:6106 MenuLoadWindowPalette
 * WHAT IT DOES: Copies one palette of three colors.
 * HOW: Six bytes a palette from D2:DB80 to $7E:A1A6 plus the place given.
 * WAITS: no.
 * Entry: the palette's number, the place. Exit: the last byte copied, in the high half; the place after it.
 */
struct r_a16_y16 MenuLoadWindowPalette(u16 palette, u16 to)
{
    enum { PALETTE_BYTES = 6 };
    u16 twice = (u16)(palette * 2);
    u8 copied = 0;

    wr16(menu_scratch, twice);
    u16 from = (u16)(twice * 2 + rd16(menu_scratch));
    for (int n = 0; n < PALETTE_BYTES; n++) {
        copied = rd8(window_palettes + from);
        wr8(sample_background_palette + to, copied);
        to++;
        from++;
    }
    return (struct r_a16_y16){ W(copied, 0), to };
}

/*
 * @routine C7:6125 MenuLoadWindowTiles
 * WHAT IT DOES: Fetches the tiles of the sample window.
 * HOW: The first tile is the background's, by the choice kept for this pattern; the eight of the frame
 * follow, by the pattern itself. Both tables have 128 bytes an entry. They go to $7E:9000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadWindowTiles(void)
{
    enum { ENTRY_BYTES = 128, FRAME_TILES = 8 };
    u16 pattern = rd8(window_skin);
    u16 from = (u16)((rd16(skin_backgrounds + pattern) & 0x00FF) * ENTRY_BYTES);
    u16 to = 0;

    for (int n = 0; n < TILE_BYTES; n++) {
        wr8(menu_tilemap + to, rd8(window_background_tiles + from));
        from++;
        to++;
    }
    from = (u16)(pattern * ENTRY_BYTES);
    wr8(menu_count_outer, FRAME_TILES);
    do {
        for (int n = 0; n < TILE_BYTES; n++) {
            wr8(menu_tilemap + to, rd8(skin_frame_tiles + from));
            from++;
            to++;
        }
    } while (dec8(menu_count_outer) != 0);
}

/* A frame tile's number, for the sample's tiles in the 512 dot picture. */
static u8 sample_tile(u8 tile)
{
    return (u8)((u8)((u8)(tile - 0x10) << 1) + 0x40);
}

/* A frame tile's attributes: turned as the table has it, with the sample's own colors in front. */
static u8 sample_attributes(u8 attributes)
{
    return (attributes & 0xE0) | 0x38;
}

/* One cell of the top edge and the one three rows below it, upside down. */
static void put_edge_cell(u16 to, u16 from, u8 turned)
{
    u8 tile = sample_tile(rd8(skin_frame_row + from));
    wr8(menu_tilemap + to, tile);
    wr8(menu_tilemap + 192 + to, tile);
    u8 attributes = sample_attributes(rd8(skin_frame_row + 1 + from)) ^ turned;
    wr8(menu_tilemap + 1 + to, attributes);
    wr8(menu_tilemap + 193 + to, attributes ^ 0x80);
}

/*
 * @routine C7:6170 MenuDrawWindowSample
 * WHAT IT DOES: Draws the sample window into the screen's tile map, 15 cells wide and 4 high.
 * HOW: The table has the left half of the frame's top edge, 30 bytes a pattern; the right half is the same
 * backward and mirrored, the bottom edge the same upside down. The sides come from a second table, 8 bytes
 * a pattern, and the inside is 13 by 2 cells of the background tile.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawWindowSample(void)
{
    enum { TOP_LEFT = 0x0182, SIDES = 0x01C2, INSIDE = 0x01C4 };
    enum { LEFT_CELLS = 7, RIGHT_CELLS = 8, INSIDE_CELLS = 13, INSIDE_ROWS = 2, NEXT_ROW = 0x26 };
    enum { BACKGROUND_CELL = 0x3C3E, MIRRORED = 0x40, UPSIDE_DOWN = 0x80 };
    u16 to = TOP_LEFT;
    u16 twice = (u16)(rd8(window_skin) * 2);

    wr16(menu_scratch, twice);
    u16 from = (u16)(twice * 16 - rd16(menu_scratch));
    wr8(menu_count_inner, LEFT_CELLS);
    do {
        put_edge_cell(to, from, 0);
        from += 2;
        to += 2;
    } while (dec8(menu_count_inner) != 0);
    wr8(menu_count_inner, RIGHT_CELLS);
    do {
        put_edge_cell(to, from, MIRRORED);
        from -= 2;
        to += 2;
    } while (dec8(menu_count_inner) != 0);

    from = (u8)(rd8(window_skin) << 3);
    to = SIDES;
    u8 tile = sample_tile(rd8(skin_frame_side + from));
    wr8(menu_tilemap + to, tile);
    wr8(menu_tilemap + 28 + to, tile);
    wr8(menu_tilemap + 64 + to, tile);
    wr8(menu_tilemap + 92 + to, tile);
    u8 attributes = sample_attributes(rd8(skin_frame_side + 1 + from));
    wr8(menu_tilemap + 1 + to, attributes);
    wr8(menu_tilemap + 29 + to, attributes ^ MIRRORED);
    wr8(menu_tilemap + 93 + to, attributes ^ (MIRRORED | UPSIDE_DOWN));
    wr8(menu_tilemap + 65 + to, attributes ^ UPSIDE_DOWN);

    to = INSIDE;
    wr16(menu_count_rows, INSIDE_ROWS);
    do {
        wr16(menu_count_inner, INSIDE_CELLS);
        do {
            wr16(menu_tilemap + to, BACKGROUND_CELL);
            to += 2;
        } while (dec16(menu_count_inner) != 0);
        to += NEXT_ROW;
    } while (dec16(menu_count_rows) != 0);
}

/*
 * @routine C7:6256 MenuRedrawWindowSample
 * WHAT IT DOES: Shows the sample anew after another pattern, background or old color was chosen.
 * HOW: Map, tiles, palettes and knobs; then asks for the map and the sprites to be sent and plays the
 * cursor's sound.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: Y as the sound routine leaves it.
 */
u16 MenuRedrawWindowSample(void)
{
    MenuDrawWindowSample();
    MenuMakeWindowSample();
    MenuShowColorParts();
    set8(menu_flags, SEND_MAP | SEND_SPRITES);
    return MenuSoundMoveFar();
}

/*
 * @routine C7:626A MenuRestoreWindowSettings
 * WHAT IT DOES: Takes back the window settings kept when the screen opened.
 * HOW: The three copies of MenuKeepWindowSettings the other way.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the count of the last loop: 0.
 */
u16 MenuRestoreWindowSettings(void)
{
    wr8(window_skin, rd8(window_skin_kept));
    for (u16 i = 0; i < COLOR_BYTES; i++) {
        wr8(skin_main_colour + i, rd8(number_digits + i));
    }
    for (u16 i = 0; i < PATTERNS; i++) {
        wr8(skin_backgrounds + i, rd8(skin_backgrounds_kept + i));
    }
    return 0;
}

/*
 * @routine C7:6292 MenuColorPartUp
 * WHAT IT DOES: Makes one part of the main color stronger by a step.
 * HOW: Stops at 31. Otherwise the color is put together again and the cursor's sound played.
 * WAITS: as the sound program's door does.
 * Entry: Y, the part, 0 to 2. Exit: Y as the sound routine leaves it, or as it came.
 */
u16 MenuColorPartUp(u16 part)
{
    u8 value = (u8)(rd8(text_return_or_colour + part) + 1);

    if (value == PART_MOST + 1) {
        return part;
    }
    wr8(text_return_or_colour + part, value);
    MenuJoinColorParts();
    return MenuSoundMoveFar();
}

/*
 * @routine C7:62A5 MenuColorPartDown
 * WHAT IT DOES: Makes one part of the main color weaker by a step.
 * HOW: Stops at 0. Otherwise the color is put together again and the cursor's sound played.
 * WAITS: as the sound program's door does.
 * Entry: Y, the part, 0 to 2. Exit: Y as the sound routine leaves it, or as it came.
 */
u16 MenuColorPartDown(u16 part)
{
    u8 value = (u8)(rd8(text_return_or_colour + part) - 1);

    if (value == 0xFF) {
        return part;
    }
    wr8(text_return_or_colour + part, value);
    MenuJoinColorParts();
    return MenuSoundMoveFar();
}

/*
 * @routine C7:62B8 MenuJoinColorParts
 * WHAT IT DOES: Puts the three parts together as the pattern's main color and moves the knobs.
 * HOW: Shifts the parts in from the top bit by bit, 15 bits, right in the color's own place, and one empty
 * bit after them. The color also goes to $7E:A22D, and the sprites are to be sent.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuJoinColorParts(void)
{
    u32 color = skin_main_colour + (u8)(rd8(window_skin) << 1);
    u16 part = 0;

    wr16(color, 0);
    wr16(menu_scratch, COLOR_PARTS);
    do {
        wr16(text_line_count, PART_BITS);
        u16 value = rd16(text_return_or_colour + part) & PART_MOST;
        do {
            u16 so_far = rd16(color);
            wr16(color, (u16)(so_far >> 1 | (value & 1) << 15));
            value >>= 1;
        } while (dec16(text_line_count) != 0);
        part++;
    } while (dec16(menu_scratch) != 0);
    wr16(color, rd16(color) >> 1);
    wr16(menu_blink_colour, rd16(color));
    MenuShowColorParts();
    set8(menu_flags, SEND_SPRITES);
}
