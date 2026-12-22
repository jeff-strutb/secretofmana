/* The font: the characters of a line become dots, with a border drawn round them. */
#include "som.h"

enum {
    FONT_ROWS = 12,
    LINE_CHARS = VER(0x20, 0x10),       /* characters drawn at a time */
    CELL_REST = VER(8, 0x28)            /* bytes from one character's rows to the next one's */
};

#if JP
static u16 swap_bytes(u16 v)
{
    return (u16)(v << 8 | v >> 8);
}

/*
 * @routine_jp C0:18E2 TextUnpackRows
 * WHAT IT DOES: Unpacks the drawn line: rows of 12 dots, two in three bytes,
 * become two bytes each, moved right by one dot.
 * HOW: Six pairs of rows for each of 16 characters. A row's first byte is its
 * left half, so the bytes change places before and after the shifts.
 * WAITS: no.
 * Entry: the packed rows at window_tile_buffer. Exit: the unpacked ones at menu_tilemap; the
 * high byte of A, and Y.
 */
struct r_a16_y8 TextUnpackRows(void)
{
    u16 x = 0, y = 0, row;

    wr8(text_places_left, LINE_CHARS);
    do {
        wr8(font_row_pairs_left, FONT_ROWS / 2);
        do {
            row = swap_bytes(rd16(window_tile_buffer + x));
            row = swap_bytes((row & 0xFFF0) >> 1);
            wr16(menu_tilemap + y, row);
            x += 1;
            y += 2;
            row = swap_bytes(rd16(window_tile_buffer + x));
            row = swap_bytes((u16)(row << 4) >> 1);
            wr16(menu_tilemap + y, row);
            x += 2;
            y += 2;
        } while (dec8(font_row_pairs_left) != 0);
    } while (dec8(text_places_left) != 0);
    TextUnpackNothing();
    return (struct r_a16_y8){ row, (u8)y };
}
#endif

/*
 * @routine C0:1663 TextUnpackNothing
 * WHAT IT DOES: Nothing: the US font's rows are whole bytes and need no unpacking.
 * HOW: Returns. It is also the return of the Japanese routine that unpacks.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextUnpackNothing(void)
{
}

/*
 * @routine C0:1664 TextDrawLine
 * WHAT IT DOES: Draws the characters of the line with the font.
 * HOW: An empty line goes straight to the next line's start, and the window's
 * program on from there, except in the menus. The US font has 12 bytes a
 * character, from $80 on, copied to menu_tilemap. The Japanese one has pages of 128
 * characters of 18 bytes; they go to window_tile_buffer through the work RAM port. There
 * the table's address is added with the carry of the sum before.
 * WAITS: no.
 * Entry: the line at text_line_buffer. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextDrawLine(u8 y)
{
    enum { MODE_MENU = 5, STEP_LINE_DONE = VER(7, 0x0B) };

    if ((rd8(text_line_count) & 0x7F) == 0 && rd8(text_mode) != MODE_MENU) {
        u16 a = TextNextLine();
        wr8(text_step, STEP_LINE_DONE);
        return (struct r_a16_y8){ a, y };
    }
#if JP
    enum { CHAR_BYTES = 18 };
    u16 x = 0, to = 0x9400;

    wr8(menu_count_outer, LINE_CHARS);
    wr8(WMADDH, 0);
    do {
        u16 before = (u16)(((rd16(text_line_buffer + x) & 0x0F00) + 0x0100) >> 1);
        wr16(menu_next_tile, before);
        u16 c = rd16(text_line_buffer + x);
        x += 2;
        c = (u16)((c - rd16(menu_next_tile)) << 1);
        wr16(menu_next_tile, c);
        bool carry = false;
        u16 dots = add16((u16)(c << 3), rd16(menu_next_tile), &carry);
        dots = add16(dots, PTR(font_letters), &carry);
        wr16(WMADDL, to);
        for (u8 i = 0; i < CHAR_BYTES; i++) {
            wr8(WMDATA, rd8(font_data_bank + dots));
            dots++;
        }
        to += CHAR_BYTES;
    } while (dec8(menu_count_outer) != 0);
    return (struct r_a16_y8){ to, (u8)to };
#else
    u16 x = 0, to = 0;
    u8 dots = 0;

    wr8(menu_count_outer, LINE_CHARS);
    do {
        u16 c = rd8(text_line_buffer + x);
        x++;
        u16 four_times = (u16)((c - 0x80) << 2);
        wr16(menu_next_tile, four_times);
        u16 from = (u16)((four_times << 1) + rd16(menu_next_tile));
        for (u8 i = 0; i < FONT_ROWS; i++) {
            dots = rd8(font_letters + from);
            wr8(menu_tilemap + to, dots);
            to++;
            from++;
        }
    } while (dec8(menu_count_outer) != 0);
    return (struct r_a16_y8){ W(dots, 0), (u8)to };
#endif
}

/* One more plane of a row: the dots are added to what is there. */
static void add_dots(u32 at, u8 dots)
{
    wr8(at, dots | rd8(at));
}

/*
 * @routine C0:15B9 TextBorderUpDown
 * WHAT IT DOES: Makes the picture of the line with a border above and below each dot.
 * HOW: The rows go into both planes one row down; then the first plane alone gets
 * them again one row higher and one row lower. A US character is one tile wide,
 * a Japanese one two, whose tiles lie $20 bytes apart.
 * WAITS: no.
 * Entry: the rows at menu_tilemap. Exit: the picture at window_tile_buffer; the high byte of
 * A, and Y.
 */
struct r_a16_y8 TextBorderUpDown(void)
{
    u16 x = 0, y = 0;
    u8 dots = 0;

    wr8(menu_count_outer, LINE_CHARS);
    do {
        for (u8 row = 0; row < FONT_ROWS; row++) {
            dots = rd8(menu_tilemap + y);
            wr8(window_tile_buffer + 4 + x, dots);
            wr8(window_tile_buffer + 5 + x, dots);
#if JP
            dots = rd8(menu_tilemap + 1 + y);
            wr8(window_tile_buffer + VER(8, 36) + x, dots);
            wr8(window_tile_buffer + VER(9, 37) + x, dots);
            y++;
#endif
            x += 2;
            y++;
        }
        x += CELL_REST;
    } while (dec8(menu_count_outer) != 0);

    x = 0;
    y = 0;
    wr8(menu_count_outer, LINE_CHARS);
    do {
        wr16(window_tile_buffer + x, 0);
        wr16(window_tile_buffer + 2 + x, 0);
#if JP
        wr16(kana_tile_buffer + 28 + x, 0);
        wr16(kana_tile_buffer + 30 + x, 0);
        wr16(kana_tile_buffer + 32 + x, 0);
        wr16(window_tile_buffer + VER(6, 34) + x, 0);
#endif
        wr16(window_tile_buffer + VER(28, 60) + x, 0);
        wr16(window_tile_buffer + VER(30, 62) + x, 0);
        for (u8 row = 0; row < FONT_ROWS; row++) {
            add_dots(window_tile_buffer + 2 + x, rd8(menu_tilemap + y));
#if JP
            add_dots(window_tile_buffer + VER(6, 34) + x, rd8(menu_tilemap + 1 + y));
            add_dots(kana_tile_buffer + 6 + x, rd8(menu_tilemap + y));
            add_dots(window_tile_buffer + VER(10, 38) + x, rd8(menu_tilemap + 1 + y));
            y++;
#else
            dots = rd8(menu_tilemap + y) | rd8(window_tile_buffer + VER(6, 34) + x);
            wr8(window_tile_buffer + VER(6, 34) + x, dots);
#endif
            x += 2;
            y++;
        }
        x += CELL_REST;
    } while (dec8(menu_count_outer) != 0);
    return (struct r_a16_y8){ (u16)VER(W(dots, 0), x), (u8)y };
}

/*
 * @routine C0:162C TextBorderSides
 * WHAT IT DOES: Adds the border to the left and the right of each dot of the line.
 * HOW: Each row goes into the first plane again, moved left and moved right by one
 * dot. The US routine moves left with a rotation whose carry is never cleared:
 * the last dot of the row before comes in at the right edge. In the Japanese one
 * the carry takes the dots from one half of the row to the other, as it should.
 * WAITS: no.
 * Entry: the rows at menu_tilemap, the picture at window_tile_buffer, the carry. Exit: the
 * high byte of A, and Y.
 */
struct r_a16_y8 TextBorderSides(bool c)
{
    u16 x = 0, y = 0;

    wr8(menu_count_outer, LINE_CHARS);
#if JP
    (void)c;
    do {
        for (u8 row = 0; row < FONT_ROWS; row++) {
            u8 right = rd8(menu_tilemap + 1 + y);
            add_dots(window_tile_buffer + VER(8, 36) + x, (u8)(right << 1));
            u8 left = rd8(menu_tilemap + y);
            add_dots(window_tile_buffer + 4 + x, (u8)(left << 1 | right >> 7));
            left = rd8(menu_tilemap + y);
            add_dots(window_tile_buffer + 4 + x, left >> 1);
            right = rd8(menu_tilemap + 1 + y);
            add_dots(window_tile_buffer + VER(8, 36) + x, (u8)((left & 1) << 7 | right >> 1));
            x += 2;
            y += 2;
        }
        x += CELL_REST;
    } while (dec8(menu_count_outer) != 0);
    return (struct r_a16_y8){ x, (u8)y };
#else
    u8 dots = 0;
    do {
        for (u8 row = 0; row < FONT_ROWS; row++) {
            u8 line = rd8(menu_tilemap + y);
            add_dots(window_tile_buffer + 4 + x, (u8)(line << 1 | c));
            line = rd8(menu_tilemap + y);
            c = line & 1;
            dots = (line >> 1) | rd8(window_tile_buffer + 4 + x);
            wr8(window_tile_buffer + 4 + x, dots);
            x += 2;
            y++;
        }
        x += CELL_REST;
    } while (dec8(menu_count_outer) != 0);
    return (struct r_a16_y8){ W(dots, 0), (u8)y };
#endif
}
