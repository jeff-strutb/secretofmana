/* The text window during the flight, where there is no layer for text: it is made of sprite tiles. */
#include "som.h"

enum { WINDOW_MESSAGE = 1 };
enum {
    MIRRORED = 0x01, UPSIDE_DOWN = 0x02,        /* bits in $A186 and $A16D: how a tile is turned */
    SEND_TILES = 0x07, SEND_START = 0x49,
    TILE_ROWS = 8
};

/*
 * The window is drawn in eight steps: four strips of its left half, from the top down, then four of the
 * right half. The first and last strip of a half hold the frame's rows, the two between them the inside.
 */

/* A left half's length: half the columns, rounded up. */
static u8 half_width(void)
{
    u8 columns = rd8(window_columns);
    return (u8)((columns >> 1) + (columns & 1));
}

/* Where the strip of the current step goes in video memory, as an offset in a table of words. */
static u16 step_entry(void)
{
    return (u16)(((rd16(window_open_step) & 0xFF) - 1) * 2);
}

/* Is the strip in the left half? When only the inside is cleared there are two strips a half, not four. */
static bool in_left_half(void)
{
    u8 first_right = rd8(window_clears_inside) ? 3 : 5;
    return rd8(window_open_step) < first_right;
}

/*
 * @routine C0:0261 WindowFlightStart
 * WHAT IT DOES: First step of drawing the window in the flight, and of clearing its inside.
 * HOW: Sets the place in video memory and the length of the letters' transfer, works out where the skin's
 * list of frame tiles (30 bytes a skin) and its background tiles (128 bytes a pattern) begin, and loads
 * the colours.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte), and Y as the loading of the colours leaves it.
 */
struct r_a16_y8 WindowFlightStart(void)
{
    struct r_a16_y8 out;

    WindowLoadPlace();
    wr8(status_level_shown, 4);
    wr16(text_vram_words, 0x0100);
    wr16(text_vram_next, rd16(window_clears_inside) & 0xFF ? 0x6580 : 0x6480);
    u16 skin = rd16(window_skin) & 0xFF;
    wr16(menu_scratch, (u16)(skin * 2));
    wr16(menu_third_work_word, (u16)(skin * 32 - rd16(menu_scratch)));
    skin = rd16(window_skin) & 0xFF;
    u16 pattern = rd16(skin_backgrounds + skin) & 0xFF;
    wr16(menu_work_word, (u16)(pattern * 128));
    out.y = WindowFlightLoadColours();
    out.a = TextAskScreenUpdate(SEND_START);
    wr8(window_strip_turn, 0);
    wr8(window_work_byte, 0);
    inc8(window_open_step);
    return out;
}

/*
 * @routine C0:02BD WindowFlightFrameRow
 * WHAT IT DOES: Draws one half of the frame's top or bottom row in the flight.
 * HOW: The skin's list of tiles is read forwards for the left half and backwards, mirrored, for the right;
 * the bottom row is upside down. The message window has an empty tile at its outer end. After the last
 * strip of the left half the list is turned round.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the low byte of the end of the tiles.
 */
u8 WindowFlightFrameRow(void)
{
    u16 end = 0;

    wr8(window_columns_left, (u8)(half_width() + 1));
    wr16(menu_second_work_word, rd16(menu_third_work_word));
    if (rd8(window_kind) == WINDOW_MESSAGE && rd8(window_open_step) < 5) {
        end = WindowFlightEmptyTile(0);
    }
    u8 step = rd8(window_open_step);
    set8(window_strip_turn, step == 1 || step == 5 ? 0 : UPSIDE_DOWN);
    wr8(menu_count_inner, 0xFF);
    end = WindowFlightFrameTiles(end);
    if (rd8(window_open_step) >= 5) {
        end = WindowFlightEmptyTile(end);
    }
    WindowSetStripLength();
    wr16(text_vram_row_step, 0x0180);
    u16 entry = step_entry();
    wr16(window_tiles_vram, rd16(flight_strip_vram + entry));
    TextAskScreenUpdate(SEND_TILES);
    if (rd8(window_open_step) == 4) {
        wr16(menu_third_work_word, (u16)(rd16(menu_second_work_word) - 2));
        wr8(window_strip_turn, MIRRORED);
    }
    inc8(window_open_step);
    return (u8)end;
}

/*
 * @routine C0:0348 WindowFlightInside
 * WHAT IT DOES: Draws one half of two rows of the window's inside in the flight, with the side of the frame.
 * HOW: The left half is an empty tile (only for the message window), the side tile and the background; the
 * right half is the background, the side tile and an empty tile. The place in the list of frame tiles is
 * put aside meanwhile. When the inside is only being cleared the strips are counted differently and go to
 * other places in video memory.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte), and Y the low byte of the end of the tiles.
 */
struct r_a16_y8 WindowFlightInside(void)
{
    u16 end = 0;

    if (rd8(window_kind) == WINDOW_MESSAGE && in_left_half()) {
        end = WindowFlightEmptyTile(0);
    }
    u16 list = rd16(menu_second_work_word);
    if (in_left_half()) {
        end = WindowFlightSideTile(end);
    }
    wr8(window_columns_left, half_width());
    wr16(menu_second_work_word, rd16(window_pattern_from));
    wr8(window_work_byte, 0);
    wr8(menu_count_inner, 0);
    end = WindowFlightBackground(end);
    if (!in_left_half()) {
        end = WindowFlightSideTile(end);
        end = WindowFlightEmptyTile(end);
    }
    wr16(menu_second_work_word, list);
    WindowSetStripLength();
    u16 entry = step_entry();
    wr16(window_tiles_vram, rd16(flight_strip_vram + entry));
    if (rd8(window_clears_inside) != 0) {
        if (rd8(window_open_step) == 2) {
            set8(window_strip_turn, MIRRORED);
        }
        entry = step_entry();
        wr16(window_tiles_vram, rd16(flight_clear_vram + entry));
        wr16(text_vram_row_step, 0x0180);
    }
    u16 a = TextAskScreenUpdate(SEND_TILES);
    inc8(window_open_step);
    return (struct r_a16_y8){ a, (u8)end };
}

/*
 * @routine C0:040F WindowFlightPause
 * WHAT IT DOES: A step of the window in the flight that only lets a frame go by.
 * HOW: Goes on to the next step.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WindowFlightPause(void)
{
    inc8(window_open_step);
}

/*
 * @routine C0:0413 WindowFlightSideTile
 * WHAT IT DOES: Makes the picture of one tile of the frame's side.
 * HOW: The side tiles stand behind the lists of the eight skins, eight bytes a skin; the first one is used.
 * WAITS: no.
 * Entry: Y the place in the tile buffer. Exit: Y the place behind the tile.
 */
u16 WindowFlightSideTile(u16 to)
{
    u16 skin = rd16(window_skin) & 0xFF;
    wr16(menu_second_work_word, (u16)(skin * 8 + 0xF0));
    wr8(menu_count_inner, 0xFF);
    wr8(window_columns_left, 1);
    return WindowFlightFrameTiles(to);
}

/*
 * @routine C0:0435 WindowFlightEmptyTile
 * WHAT IT DOES: Puts an empty tile in the buffer.
 * HOW: 32 bytes of zero, or three tiles' worth if the window's number were 3, which it never is.
 * WAITS: no.
 * Entry: X the place in the tile buffer. Exit: Y the place behind the tile.
 */
u16 WindowFlightEmptyTile(u16 to)
{
    u8 count = rd8(window_kind) == 3 ? 0x60 : 0x20;

    do {
        wr8(window_tile_buffer + to, 0);
        to++;
    } while (--count != 0);
    return to;
}

/*
 * @routine C0:044C WindowFlightBackground
 * WHAT IT DOES: Makes the pictures of a run of background tiles.
 * HOW: The first tile of the pattern that belongs to the skin, over and over, $A164 times.
 * WAITS: no.
 * Entry: Y the place in the tile buffer. Exit: Y the place behind the tiles.
 */
u16 WindowFlightBackground(u16 to)
{
    enum { BACKGROUNDS = 0x0400 };      /* behind the frame tiles of the eight skins */

    do {
        to = WindowFlightTile((u16)(BACKGROUNDS + rd16(menu_work_word)), to);
    } while (dec8(window_columns_left) != 0);
    return to;
}

/*
 * @routine C0:0478 WindowFlightFrameTiles
 * WHAT IT DOES: Makes the pictures of a run of frame tiles from the skin's list.
 * HOW: Each entry is a tile of the window map. Its two flip bits, turned over by those of the strip, say
 * how the picture is turned; its number less $10 is the tile among the skin's eight. The left half goes
 * forwards through the list, the right half backwards.
 * WAITS: no.
 * Entry: Y the place in the tile buffer. Exit: Y the place behind the tiles.
 */
u16 WindowFlightFrameTiles(u16 to)
{
    do {
        wr8(window_work_byte, rd8(window_strip_turn));
        u16 entry = rd16(menu_second_work_word);
        u8 turned = rd8(skin_frame_row + 1 + entry) >> 6;
        wr8(window_work_byte, turned ^ rd8(window_work_byte));
        u8 tile = rd8(skin_frame_row + entry);
        wr16(menu_second_work_word, (u16)(rd8(window_open_step) >= 5 ? entry - 2 : entry + 2));
        wr16(menu_scratch, (u16)(tile - 0x10));
        u16 skin = rd16(window_skin) & 0xFF;
        u16 picture = (u16)((skin * 8 + rd16(menu_scratch)) << 4);
        to = WindowFlightTile(picture, to);
    } while (dec8(window_columns_left) != 0);
    return to;
}

/*
 * @routine C0:04D0 WindowFlightTile
 * WHAT IT DOES: Makes the picture of one tile, turned as $A16D says.
 * HOW: Four routines in a table: as it is, mirrored, upside down, and both.
 * WAITS: no.
 * Entry: X the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
 */
u16 WindowFlightTile(u16 picture, u16 to)
{
    u8 turned = (u8)(rd8(window_work_byte) << 1);
    return WindowFlightTileFlipTable(turned, picture, to);
}

/* The upper two bit planes of a row: the third gets `third` and what the first has, the fourth nothing. */
static void put_upper_planes(u16 to, u8 third)
{
    third |= rd8(window_tile_buffer + to);
    wr8(window_tile_buffer + 16 + to, third);
    wr8(window_tile_buffer + 17 + to, 0);
}

/*
 * @routine C0:04E2 WindowFlightTilePlain
 * WHAT IT DOES: Turns one tile of two bit planes into a sprite tile of four, as it is.
 * HOW: The first two planes are copied. The third has every dot that is not empty; for the background
 * ($A171 is 0) the second plane does not count. The fourth is empty.
 * WAITS: no.
 * Entry: A the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
 */
u16 WindowFlightTilePlain(u16 picture, u16 to)
{
    for (int row = 0; row < TILE_ROWS; row++) {
        wr8(window_tile_buffer + to, rd8(skin_frame_tiles + picture));
        u8 second = rd8(skin_frame_tiles + 1 + picture);
        wr8(window_tile_buffer + 1 + to, second);
        put_upper_planes(to, second & rd8(menu_count_inner));
        picture = (u16)(picture + 2);
        to = (u16)(to + 2);
    }
    return (u16)(to + 16);
}

/*
 * @routine C0:0515 WindowFlightTileUpsideDown
 * WHAT IT DOES: The same with the tile upside down.
 * HOW: From the last row up. The second plane always counts.
 * WAITS: no.
 * Entry: A the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
 */
u16 WindowFlightTileUpsideDown(u16 picture, u16 to)
{
    picture = (u16)(picture + 14);
    for (int row = 0; row < TILE_ROWS; row++) {
        wr8(window_tile_buffer + to, rd8(skin_frame_tiles + picture));
        u8 second = rd8(skin_frame_tiles + 1 + picture);
        wr8(window_tile_buffer + 1 + to, second);
        put_upper_planes(to, second);
        picture = (u16)(picture - 2);
        to = (u16)(to + 2);
    }
    return (u16)(to + 16);
}

/* A byte of a tile with its eight dots in the other order. The rows still to do ride in the high byte. */
static u8 mirror(int row, u8 dots)
{
    return LO(WindowMirrorByte(W(TILE_ROWS - row, dots)));
}

/*
 * @routine C0:054D WindowFlightTileMirrored
 * WHAT IT DOES: The same with the tile mirrored left to right.
 * HOW: Each byte has its bits turned round. The second plane always counts.
 * WAITS: no.
 * Entry: A the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
 */
u16 WindowFlightTileMirrored(u16 picture, u16 to)
{
    for (int row = 0; row < TILE_ROWS; row++) {
        wr8(window_tile_buffer + to, mirror(row, rd8(skin_frame_tiles + picture)));
        u8 second = mirror(row, rd8(skin_frame_tiles + 1 + picture));
        wr8(window_tile_buffer + 1 + to, second);
        put_upper_planes(to, second);
        picture = (u16)(picture + 2);
        to = (u16)(to + 2);
    }
    return (u16)(to + 16);
}

/*
 * @routine C0:0583 WindowFlightTileTurned
 * WHAT IT DOES: The same with the tile mirrored and upside down.
 * HOW: From the last row up, each byte with its bits turned round.
 * WAITS: no.
 * Entry: A the place among the skins' tiles, Y the place in the tile buffer. Exit: Y the place behind it.
 */
u16 WindowFlightTileTurned(u16 picture, u16 to)
{
    picture = (u16)(picture + 14);
    for (int row = 0; row < TILE_ROWS; row++) {
        wr8(window_tile_buffer + to, mirror(row, rd8(skin_frame_tiles + picture)));
        u8 second = mirror(row, rd8(skin_frame_tiles + 1 + picture));
        wr8(window_tile_buffer + 1 + to, second);
        put_upper_planes(to, second);
        picture = (u16)(picture - 2);
        to = (u16)(to + 2);
    }
    return (u16)(to + 16);
}

/* A palette's place in the table: six bytes each. Twice the number is left in $A173. */
static u16 palette_offset(u8 number)
{
    wr16(menu_scratch, (u16)(number * 2));
    return (u16)(number * 4 + rd16(menu_scratch));
}

/*
 * @routine C0:05C3 WindowFlightLoadColours
 * WHAT IT DOES: Loads the colours of the window for the flight, in the last of the sprite palettes.
 * HOW: The skin's frame palette and behind it the background's, then the skin's main colour once more over
 * the second colour.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the low byte of the end of the palette read last.
 */
u8 WindowFlightLoadColours(void)
{
    u8 skin = rd8(window_skin);
    u16 palette = palette_offset(rd8(skin_frame_palette + skin));
    WindowLoadPalette(0x01E0, palette);
    u8 skin_now = rd8(window_skin);
    palette = palette_offset(rd8(skin_background_palette + skin_now));
    u8 y = WindowLoadPalette(0x01E8, palette);
    wr16(sprite_palettes + 228, rd16(skin_main_colour + 2u * skin));
    return y;
}

/*
 * @routine C0:0D7F WindowSetStripLength
 * WHAT IT DOES: Sets the length of the next transfer to video memory to $100 bytes, eight sprite tiles.
 * HOW: One word.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WindowSetStripLength(void)
{
    wr16(window_tiles_bytes, 0x0100);
}

/*
 * @routine C0:0E2A WindowMirrorByte
 * WHAT IT DOES: Turns the bits of a byte round, so that a row of a tile is mirrored.
 * HOW: The bits leave the byte at the top and enter the result from the top, one at a time.
 * WAITS: no.
 * Entry: A the byte; the high byte is kept. Exit: A the same with the byte turned round.
 */
u16 WindowMirrorByte(u16 a)
{
    u8 dots = LO(a);

    wr8(piece_attributes, 0);
    for (int i = 0; i < 8; i++) {
        wr8(piece_attributes, (u8)(rd8(piece_attributes) >> 1 | (dots & 0x80)));
        dots = (u8)(dots << 1);
    }
    return W(HI(a), rd8(piece_attributes));
}
