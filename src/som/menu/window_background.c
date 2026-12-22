/* The window's background pattern behind the drawn text. */
#include "som.h"

enum { MODE_SPRITES = 7, STATE_EDGE_KEPT = 0x20 };

/*
 * @routine C0:14EB TextFillBackground
 * WHAT IT DOES: Puts the window's background pattern behind the drawn line, a step of
 * the window's program.
 * HOW: Upper and lower tiles in two passes. For text made of sprites window_open_step is
 * counted up and down again, which changes nothing. A window of kind 1 has one
 * more thing to do, and asks for it at the next blank.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextFillBackground(void)
{
    if (rd8(text_mode) == MODE_SPRITES) {
        WindowFlightPause();
        dec8(window_open_step);
    }
    WindowFindPattern();
    TextFillUpperTiles();
    struct r_a16_y8 r = TextFillLowerTiles();
    inc8(text_step);
    if (rd8(window_kind) == 1) {
        r = WindowLoadColours();
        set8(text_status, 0x20);
    }
    return r;
}

/*
 * @routine C0:151A TextFillUpperTiles
 * WHAT IT DOES: Fills the upper tiles of the line with the background.
 * HOW: 14 pairs of columns from the first tile on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextFillUpperTiles(void)
{
    (void)TextFillTiles(0x0E, 0x0000);
}

/*
 * @routine C0:1521 TextFillLowerTiles
 * WHAT IT DOES: Fills the lower tiles of the line with the background.
 * HOW: 14 pairs of columns from the second tile on.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextFillLowerTiles(void)
{
    return TextFillTiles(0x0E, 0x0010);
}

/*
 * @routine C0:1526 TextFillTiles
 * WHAT IT DOES: Fills every second tile of the line with the background.
 * HOW: TextFillTilePair for each pair of columns; the tiles stepped over belong to
 * the other half of the line.
 * WAITS: no.
 * Entry: A the pairs, Y the first tile's offset. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextFillTiles(u8 a, u16 y)
{
    do {
        y = TextFillTilePair(y);
        y += 0x10;
    } while (--a != 0);
    return (struct r_a16_y8){ W(HI(y), 0), (u8)y };
}

/* One tile: the pattern shows where the first plane of the text is empty. */
static u16 fill_tile(u16 y)
{
    u16 pattern = rd16(window_pattern_from);
    do {
        u8 empty = (u8)(0xFF - rd8(VER(window_tile_buffer, menu_tilemap) + y));
        for (u8 plane = 0; plane < 2; plane++) {
            u8 dots = empty & rd8(window_background_tiles + pattern);
            dots |= rd8(VER(window_tile_buffer, menu_tilemap) + y);
            wr8(menu_tilemap + y, dots);
            pattern++;
            y++;
        }
    } while (dec8(menu_count_rows) != 0);
    return y;
}

/*
 * @routine C0:1539 TextFillTilePair
 * WHAT IT DOES: Puts the background behind two tiles that lie side by side.
 * HOW: Eight rows of two planes each. A dot is free where the first of a row's two
 * bytes has none, for the border has it too. The US version takes the text from
 * window_tile_buffer and leaves the result at menu_tilemap; the Japanese one works in place.
 * WAITS: no.
 * Entry: Y the first tile's offset, the pattern's at window_pattern_from. Exit: Y behind the
 * second tile.
 */
u16 TextFillTilePair(u16 y)
{
    wr8(menu_count_rows, 8);
    y = fill_tile(y);
    wr8(menu_count_rows, 8);
    y += 0x10;
    return fill_tile(y);
}

/*
 * @routine C0:159E WindowFindPattern
 * WHAT IT DOES: Finds the background pattern of the player whose window it is.
 * HOW: The pattern's number is skin_backgrounds of the player; a pattern has 128 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the offset at window_pattern_from.
 */
void WindowFindPattern(void)
{
    u8 player = rd8(window_skin);
    u8 pattern = rd8(skin_backgrounds + player);
    wr16(window_pattern_from, (u16)(pattern * 128));
}

#if JP
/*
 * @routine_jp C0:1706 TextJoinKanaFirst
 * WHAT IT DOES: Lays the drawn characters of 14 dots side by side on tiles, first step:
 * brings back the edge of a tile an earlier piece of text ended on.
 * HOW: Only when the line does not start at a multiple of four characters and an edge
 * was kept: its 32 bytes go to the front and the rest follows behind them.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextJoinKanaFirst(void)
{
    enum { TILE_PAIR = 0x20 };

    u8 shown = rd8(text_line_shown);
    wr8(menu_count_outer, shown);
    if ((shown & 3) != 0 && (rd8(text_state) & STATE_EDGE_KEPT) != 0) {
        for (u16 i = 0; i < TILE_PAIR; i++) {
            wr8(menu_tilemap + i, rd8(number_digits + i));
        }
        wr16(menu_scratch, TILE_PAIR);
        clear8(text_state, STATE_EDGE_KEPT);
    }
    return TextJoinKana();
}

/*
 * @routine_jp C0:1736 TextJoinKana
 * WHAT IT DOES: Lays the next four drawn characters of 14 dots side by side on tiles.
 * HOW: One routine for each of the four ways a character can lie on its tiles. The
 * places read and written are kept for the next step. When text_caller is 1 and the
 * window is not held back by money_window_open, two more things are asked for at the next
 * blank, and one is taken back.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextJoinKana(void)
{
    u16 y = rd16(menu_scratch);
    struct r_a16_x16_y16 r;
    u8 left = 4;

    do {
        u16 index = (u16)((rd8(menu_count_outer) & 3) * 2);
        r = TextJoinKanaTable(index, y);
        y = r.y;
        wr16(menu_dma_bytes, r.x);
        inc8(menu_count_outer);
    } while (--left != 0);
    inc8(text_step);
    wr16(menu_dma_bytes, r.x);
    wr16(menu_scratch, y);
    if (rd8(text_caller) == 1 && (rd8(money_window_open) & 1) == 0) {
        set8(window_requests, 0x08);
        set8(text_status, 0x04);
        if (rd8(text_caller) == 1) {
            clear8(text_status, 0x20);
        }
    }
    return (struct r_a16_y8){ r.a, (u8)y };
}

/*
 * @routine_jp C0:1788 TextJoinKanaPlain
 * WHAT IT DOES: Lays down the first character of four, which starts on a tile's edge.
 * HOW: Copies its four tiles.
 * WAITS: no.
 * Entry: Y where to at menu_tilemap. Exit: X and Y behind the character; the high byte
 * of A.
 */
struct r_a16_x16_y16 TextJoinKanaPlain(u16 y)
{
    u16 x = rd16(menu_dma_bytes);
    u8 dots = 0;

    for (u8 i = 0; i < 0x40; i++) {
        dots = rd8(window_tile_buffer + x);
        wr8(menu_tilemap + y, dots);
        x++;
        y++;
    }
    return (struct r_a16_x16_y16){ W(dots, 0), x, y };
}

/*
 * @routine_jp C0:179B TextJoinKanaBy2
 * WHAT IT DOES: Lays down the second character of four, which starts 6 dots into a tile.
 * HOW: Moves its dots left by 2; what goes over comes into the tiles before.
 * WAITS: no.
 * Entry: Y where to at menu_tilemap. Exit: X and Y behind the character; the high byte
 * of A.
 */
struct r_a16_x16_y16 TextJoinKanaBy2(u16 y)
{
    wr8(menu_scratch, 2);
    return TextJoinKanaShifted(y);
}

/*
 * @routine_jp C0:17A4 TextJoinKanaBy4
 * WHAT IT DOES: Lays down the third character of four, which starts 4 dots into a tile.
 * HOW: Moves its dots left by 4; what goes over comes into the tiles before.
 * WAITS: no.
 * Entry: Y where to at menu_tilemap. Exit: X and Y behind the character; the high byte
 * of A.
 */
struct r_a16_x16_y16 TextJoinKanaBy4(u16 y)
{
    wr8(menu_scratch, 4);
    return TextJoinKanaShifted(y);
}

/*
 * @routine_jp C0:17AD TextJoinKanaBy6
 * WHAT IT DOES: Lays down the fourth character of four, which starts 2 dots into a tile.
 * HOW: Moves its dots left by 6; what goes over comes into the tiles before. Its last
 * two tiles are empty then, so the next character starts on them.
 * WAITS: no.
 * Entry: Y where to at menu_tilemap. Exit: X behind the character, Y where the next
 * goes; the high byte of A.
 */
struct r_a16_x16_y16 TextJoinKanaBy6(u16 y)
{
    wr8(menu_scratch, 6);
    struct r_a16_x16_y16 r = TextJoinKanaShifted(y);
    r.y -= 0x20;
    r.a = r.y;
    return r;
}

/*
 * @routine_jp C0:17C0 TextJoinKanaShifted
 * WHAT IT DOES: Lays down a character whose dots move left by a few places.
 * HOW: 64 bytes; the dots that go over the left edge are added to the tile one column
 * before, 32 bytes back.
 * WAITS: no.
 * Entry: Y where to at menu_tilemap, the places at menu_scratch. Exit: X and Y behind the
 * character; the high byte of A.
 */
struct r_a16_x16_y16 TextJoinKanaShifted(u16 y)
{
    u16 x = rd16(menu_dma_bytes);
    u16 shifted;

    wr8(letter_bytes_left, 0x40);
    do {
        u8 dots = rd8(window_tile_buffer + x);
        u8 places = rd8(menu_scratch);
        shifted = TextShiftDots(W(dots, places));
        wr8(menu_tilemap + y, LO(shifted));
        u8 before = rd8(tile_before_line + y);
        before |= rd8(pad_setup_bits);
        wr8(tile_before_line + y, before);
        x++;
        y++;
    } while (dec8(letter_bytes_left) != 0);
    return (struct r_a16_x16_y16){ shifted, x, y };
}

/*
 * @routine_jp C0:17E6 TextShiftDots
 * WHAT IT DOES: Moves a byte of dots left by a number of places.
 * HOW: What goes over the edge gathers in pad_setup_bits.
 * WAITS: no.
 * Entry: A the dots in its high byte, the places in its low one. Exit: the dots moved,
 * with a high byte of 0.
 */
u16 TextShiftDots(u16 a)
{
    u8 dots = HI(a), places = LO(a);

    wr8(pad_setup_bits, 0);
    do {
        u8 over = dots >> 7;
        dots = (u8)(dots << 1);
        u8 gathered = rd8(pad_setup_bits);
        wr8(pad_setup_bits, (u8)(gathered << 1 | over));
    } while (--places != 0);
    return dots;
}
#endif
