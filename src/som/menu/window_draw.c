/* The menu's windows and fixed pictures, laid out from a list in ROM. */
#include "som.h"

enum {
    /* menu flags, $A20A */
    KEEP_INSIDE = 0x08,         /* the window gets no text of its own */
    LETTER_GRID = 0x10,
    IS_CHOICE = 0x20,           /* the cursor can stand on the window */
    GRID_ACTIVE = 0x40,
    /* bytes from one row of the tile map to the next */
    ROW = 0x0040
};

/* Picks up a piece's place from the list and draws the piece there. */
static u16 place_piece(u16 list, u16 piece)
{
    u16 at = rd16(window_data_bank + list);
    WindowDrawPiece(at, piece);
    return (u16)(list + 2);
}

/*
 * @routine C0:2443 WindowDrawList
 * WHAT IT DOES: Draws everything on a screen's window list.
 * HOW: The second word of the screen's record points at it. Each entry begins with a
 * byte: bits 0 to 4 what it is, 1 a window and 2 to 9 a fixed picture; bit 7 a window
 * whose inside is left alone; bit 6 one the cursor can stand on. Zero ends the list.
 * WAITS: no.
 * Entry: nothing. Exit: the end of the list.
 */
u16 WindowDrawList(void)
{
    u16 record = (u16)(rd16(menu_record) + 2);
    u16 list = rd16(window_data_bank + record);
    for (;;) {
        clear8(menu_flags, KEEP_INSIDE);
        u8 entry = rd8(window_data_bank + list);
        if (entry == 0) {
            return list;
        }
        list++;
        if (entry & 0x80) {
            set8(menu_flags, KEEP_INSIDE | LETTER_GRID);
        }
        if (entry & 0x40) {
            set8(menu_flags, IS_CHOICE);
        }
        u8 kind = (u8)((entry & 0x1F) - 1);
        list = WindowPieceTable((u8)(kind << 1), list);
    }
}

/*
 * @routine C0:248F WindowDraw
 * WHAT IT DOES: Draws one window, frame and inside.
 * HOW: The entry gives its place in the tile map, then its height in rows and its width
 * in cells without the frame. One the cursor can stand on is noted at $A1E0, four bytes
 * each: place and size.
 * WAITS: no.
 * Entry: where in bank C7 the entry goes on. Exit: the place after it.
 */
u16 WindowDraw(u16 list)
{
    u16 at = rd16(window_data_bank + list);
    list += 2;
    u16 size = rd16(window_data_bank + list);
    list += 2;
    wr16(window_rows_left, size);
    wr16(window_rows, size);
    if (rd8(menu_flags) & IS_CHOICE) {
        u16 choice = (u16)((rd16(menu_choice_count) & 0x00FF) * 4);
        wr16(choice_windows + choice, at);
        wr16(choice_windows + 2 + choice, rd16(window_rows));
        inc8(menu_choice_count);
        clear8(menu_flags, IS_CHOICE);
    }
    at = WindowDrawTop(at);
    at = WindowDrawInside(at);
    WindowDrawBottom(at);
    clear8(menu_flags, GRID_ACTIVE);
    return list;
}

/*
 * @routine C0:24E3 WindowDrawInside
 * WHAT IT DOES: Draws a window's rows between its top and its bottom edge.
 * HOW: Two rows at a time, a line of text: left edge, the inside filled with the next
 * text tiles or passed over, right edge mirrored. After a row that was passed over the
 * original is still working with 16-bit numbers when it sets the width again, so that
 * the byte after the counter gets the byte after the width.
 * WAITS: no.
 * Entry: the place of the first row in the tile map. Exit: the place of the bottom edge.
 */
u16 WindowDrawInside(u16 row)
{
    do {
        wr16(menu_tilemap + row, 0x2022);
        wr16(menu_tilemap + 64 + row, 0x2022);
        u16 at = (u16)(row + 2);
        if (rd16(menu_flags) & KEEP_INSIDE) {
            at = WindowSkipInside(at);
            wr16(window_columns_left, rd16(window_columns));
        } else {
            at = WindowFillInside(at);
            wr8(window_columns_left, rd8(window_columns));
        }
        wr16(menu_tilemap + at, 0x6022);
        wr16(menu_tilemap + 64 + at, 0x6022);
        row += 2 * ROW;
        dec8(window_rows_left);
    } while (dec8(window_rows_left) != 0);
    return row;
}

/*
 * @routine C0:2523 WindowSkipInside
 * WHAT IT DOES: Goes past the inside of a window's row without touching it.
 * HOW: Two bytes a cell, as many cells as the window is wide.
 * WAITS: no.
 * Entry: the place of the first cell. Exit: the place after the last.
 */
u16 WindowSkipInside(u16 at)
{
    u16 bytes = (u16)((rd16(window_columns) & 0x00FF) * 2);
    wr16(menu_scratch, at);
    return (u16)(bytes + rd16(menu_scratch));
}

#if JP
/*
 * @routine_jp C0:2870 WindowFillLetterGrid
 * WHAT IT DOES: Would fill a window's row with letters in groups of five, for the name
 * screen. Nothing calls it.
 * HOW: Seven cells fewer than the window is wide; a gap of one cell after the fifth,
 * fifteenth and twentieth letter and of two after the tenth. On the fourth row from the
 * end the windows after it get their text back.
 * WAITS: no.
 * Entry: the place of the first cell. Exit: nothing.
 */
void WindowFillLetterGrid(u16 at)
{
    wr8(window_columns_left, (u8)(rd8(window_columns_left) - 7));
    wr8(status_level_shown, 0);
    at += 2;
    u16 tile = rd16(menu_next_tile);
    do {
        wr16(menu_tilemap + at, tile);
        tile += 2;
        wr16(menu_tilemap + 64 + at, tile);
        tile += 2;
        at += 2;
        inc8(status_level_shown);
        u8 letters = rd8(status_level_shown);
        if (letters == 10) {
            at += 4;
        } else if (letters == 5 || letters == 15 || letters == 20) {
            at += 2;
        }
    } while (dec8(window_columns_left) != 0);
    wr16(menu_next_tile, tile | 0x2000);
    if (rd8(window_rows_left) == 4) {
        clear8(menu_flags, KEEP_INSIDE);
    }
}
#endif

/*
 * @routine C0:2533 WindowFillInside
 * WHAT IT DOES: Fills a line of a window's inside with the next text tiles.
 * HOW: The tiles were made in order, upper and lower one of each cell, so the map only
 * counts on from $A1C7.
 * WAITS: no.
 * Entry: the place of the first cell; the width is counted down in $A164.
 * Exit: the place after the last.
 */
u16 WindowFillInside(u16 at)
{
    u16 tile = rd16(menu_next_tile);
    do {
        wr16(menu_tilemap + at, tile);
        tile += 2;
        wr16(menu_tilemap + 64 + at, tile);
        tile += 2;
        at += 2;
    } while (dec8(window_columns_left) != 0);
    wr16(menu_next_tile, tile | 0x2000);
    return at;
}

/*
 * @routine C0:2556 WindowDrawTop
 * WHAT IT DOES: Draws a window's top edge.
 * HOW: Corner, edge, the corner mirrored.
 * WAITS: no.
 * Entry: the window's place in the tile map. Exit: the place of the next row.
 */
u16 WindowDrawTop(u16 row)
{
    wr16(menu_tilemap + row, 0x2020);
    u16 at = WindowDrawEdge(0x2024, (u16)(row + 2));
    wr16(menu_tilemap + at, 0x6020);
    return (u16)(row + ROW);
}

/*
 * @routine C0:2576 WindowDrawBottom
 * WHAT IT DOES: Draws a window's bottom edge.
 * HOW: The top edge's tiles upside down.
 * WAITS: no.
 * Entry: the place of the edge in the tile map. Exit: nothing.
 */
void WindowDrawBottom(u16 row)
{
    wr16(menu_tilemap + row, 0xA020);
    u16 at = WindowDrawEdge(0xA024, (u16)(row + 2));
    wr16(menu_tilemap + at, 0xE020);
}

/*
 * @routine C0:2596 WindowDrawEdge
 * WHAT IT DOES: Repeats a tile along a window's top or bottom edge.
 * HOW: Counts the width down in $A164 and sets it again after.
 * WAITS: no.
 * Entry: A the tile map entry, X the first cell's place. Exit: the place after the last.
 */
u16 WindowDrawEdge(u16 entry, u16 at)
{
    do {
        wr16(menu_tilemap + at, entry);
        at += 2;
    } while (dec8(window_columns_left) != 0);
    wr8(window_columns_left, rd8(window_columns));
    return at;
}

/*
 * @routine C0:2626 WindowPieceTinted
 * WHAT IT DOES: Draws picture 2 of a window list, two by two tiles, with attributes from the list.
 * HOW: The byte after its place is put over every tile's attributes: a palette.
 * WAITS: no.
 * Entry: where in bank C7 the entry goes on. Exit: the place after it.
 */
u16 WindowPieceTinted(u16 list)
{
    u16 at = rd16(window_data_bank + list);
    list += 2;
    wr8(piece_attributes, rd8(window_data_bank + list));
    list++;
    WindowDrawPiece(at, VER(0x77C7, 0x7706));
    wr8(piece_attributes, 0);
    return list;
}

/*
 * @routine C0:2642 WindowPiecePad
 * WHAT IT DOES: Draws picture 3, the buttons of the controller, eight by six tiles.
 * HOW: There are two, turned round against each other. The character's number plus one
 * is looked for in the three members' bytes at $D9; bits 0 and 1 of the byte with the
 * same place at $EE choose. When it is not there the byte after the three is taken.
 * WAITS: no.
 * Entry: where in bank C7 the entry goes on. Exit: the place after it.
 */
u16 WindowPiecePad(u16 list)
{
    u16 at = rd16(window_data_bank + list);
    u8 character = (u8)(rd8(menu_character) + 1);
    u16 member = 0;
    while (member != 3 && rd8(DP(player_hero_bits, member)) != character) {
        member++;
    }
    u16 piece = VER(0x7703, 0x7642);
    if (rd8(DP(pad_layouts, member)) & 3) {
        piece = VER(0x7765, 0x76A4);
    }
    WindowDrawPiece(at, piece);
    return (u16)(list + 2);
}

/*
 * @routine C0:266D WindowPieceFour
 * WHAT IT DOES: Draws picture 4 of a window list, four by four tiles.
 * HOW: Reads its place and draws it with the general routine.
 * WAITS: no.
 * Entry: where in bank C7 the entry goes on. Exit: the place after it.
 */
u16 WindowPieceFour(u16 list)
{
    return place_piece(list, VER(0x76AF, 0x75EE));
}

/*
 * @routine C0:267B WindowPieceFive
 * WHAT IT DOES: Draws picture 5 of a window list, four by two tiles.
 * HOW: Reads its place and draws it with the general routine.
 * WAITS: no.
 * Entry: where in bank C7 the entry goes on. Exit: the place after it.
 */
u16 WindowPieceFive(u16 list)
{
    return place_piece(list, VER(0x76E3, 0x7622));
}

/*
 * @routine C0:2689 WindowPieceSix
 * WHAT IT DOES: Draws picture 6 of a window list, four by two tiles, the same as picture 5.
 * HOW: Reads its place and draws it with the general routine.
 * WAITS: no.
 * Entry: where in bank C7 the entry goes on. Exit: the place after it.
 */
u16 WindowPieceSix(u16 list)
{
    return place_piece(list, VER(0x76D1, 0x7610));
}

/*
 * @routine C0:2697 WindowPieceSeven
 * WHAT IT DOES: Draws picture 7 of a window list, three by two tiles.
 * HOW: Reads its place and draws it with the general routine.
 * WAITS: no.
 * Entry: where in bank C7 the entry goes on. Exit: the place after it.
 */
u16 WindowPieceSeven(u16 list)
{
    return place_piece(list, VER(0x76F5, 0x7634));
}

/*
 * @routine C0:26A5 WindowPieceGauge
 * WHAT IT DOES: Draws picture 8 of a window list, the empty gauge of nine tiles in a row.
 * HOW: Reads its place and draws it with the general routine.
 * WAITS: no.
 * Entry: where in bank C7 the entry goes on. Exit: the place after it.
 */
u16 WindowPieceGauge(u16 list)
{
    return place_piece(list, VER(0x77D1, 0x7710));
}

/*
 * @routine C0:26B3 WindowPieceBoard
 * WHAT IT DOES: Draws picture 9 of a window list, a board of four by four squares in two colors.
 * HOW: Each square is four by four cells. The attributes change at every square and once
 * more at the end of a row, so that neighbors differ both ways.
 * WAITS: no.
 * Entry: where in bank C7 the entry goes on. Exit: the place after it.
 */
u16 WindowPieceBoard(u16 list)
{
    enum { ONE_COLOR = 0x38, OTHER_COLOR = 0x04 };

    u16 row = rd16(window_data_bank + list);
    u8 attributes = ONE_COLOR;
    wr8(menu_work_word, 4);
    do {
        u16 at = row;
        wr8(menu_count_inner, 4);
        do {
            WindowBoardSquare(attributes, at);
            at += 8;
            attributes ^= OTHER_COLOR;
        } while (dec8(menu_count_inner) != 0);
        row += 4 * ROW;
        attributes ^= OTHER_COLOR;
    } while (dec8(menu_work_word) != 0);
    return (u16)(list + 2);
}

/*
 * @routine C0:26FC WindowBoardSquare
 * WHAT IT DOES: Fills one square of the board.
 * HOW: Four rows of four cells, all tile $26.
 * WAITS: no.
 * Entry: A the attributes, X the square's place in the tile map. Exit: nothing.
 */
void WindowBoardSquare(u8 attributes, u16 row)
{
    wr8(menu_count_rows, 4);
    do {
        u16 at = row;
        wr8(menu_count_outer, 4);
        do {
            wr8(menu_tilemap + at, 0x26);
            at++;
            wr8(menu_tilemap + at, attributes);
            at++;
        } while (dec8(menu_count_outer) != 0);
        row += ROW;
    } while (dec8(menu_count_rows) != 0);
}

/*
 * @routine C0:272B WindowDrawPiece
 * WHAT IT DOES: Draws a fixed picture from bank C7 into the tile map.
 * HOW: Its first bytes are width and height, then follow the map entries row by row.
 * $A198 is put over the attributes.
 * WAITS: no.
 * Entry: X the place in the tile map, Y the picture in bank C7. Exit: nothing.
 */
void WindowDrawPiece(u16 row, u16 piece)
{
    wr8(menu_scratch + 1, rd8(window_data_bank + 1 + piece));
    wr8(menu_scratch, rd8(window_data_bank + piece));
    wr8(menu_count_outer, rd8(menu_scratch + 1));
    do {
        u16 at = row;
        wr8(menu_count_inner, rd8(menu_scratch));
        do {
            wr8(menu_tilemap + at, rd8(window_data_bank + 2 + piece));
            u8 attributes = rd8(window_data_bank + 3 + piece);
            attributes |= rd8(piece_attributes);
            wr8(menu_tilemap + 1 + at, attributes);
            at += 2;
            piece += 2;
        } while (dec8(menu_count_inner) != 0);
        row += ROW;
    } while (dec8(menu_count_outer) != 0);
}
