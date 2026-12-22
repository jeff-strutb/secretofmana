/* The text appears character by character: tiles for the video RAM, and the
   tile map of the window behind them. */
#include "som.h"

enum { STATE_LINE_FULL = 0x01, STATE_EDGE_KEPT = 0x20, COUNT_TEXT_ENDED = 0x80 };

/* The next two tiles of the text, one above the other, go into the window's map. */
static u16 put_next_tiles(void)
{
    wr8(window_put_column, rd8(text_column));
    wr8(window_put_row, rd8(text_row));
    u16 tile = rd16(text_free_tile);
    WindowPutTile(tile);
    tile++;
    inc8(window_put_row);
    struct r_a16_x16 r = WindowPutTile(tile);
    dec8(window_put_row);
    inc8(window_put_column);
    tile++;
    wr16(text_free_tile, tile);
    wr8(text_column, rd8(window_put_column));
    u8 row = rd8(window_put_row);
    wr8(text_row, row);
    return W(HI(r.a), row);
}

#if JP
/*
 * @routine_jp C0:13A0 TextShowNextKana
 * WHAT IT DOES: Shows the character just sent to the video RAM.
 * HOW: Four characters of 14 dots take seven tiles across: the first three of each
 * four need two more columns in the window, the fourth one.
 * WAITS: no.
 * Entry: Y is handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y16 TextShowNextKana(u16 y)
{
    if ((rd8(text_line_shown) & 3) == 3) {
        return TextShowNextChar(y);
    }
    u16 a = TextPutTwoColumns();
    return TextCountChar(a, y);
}
#endif

/*
 * @routine C0:13A0 TextShowNextChar
 * WHAT IT DOES: Shows the next column of the text and counts the character.
 * HOW: One pair of tiles into the window's map, then TextCountChar.
 * WAITS: no.
 * Entry: Y is handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y16 TextShowNextChar(u16 y)
{
#if JP
    u16 a = TextPutTileColumn();
    return TextCountChar(a, y);
#else
    struct r_a16_y16 r = TextPutTiles(0, y);
    return TextCountChar(r.a, r.y);
#endif
}

/*
 * @routine C0:13A3 TextCountChar
 * WHAT IT DOES: Counts a character shown, and sees whether the line is done.
 * HOW: The line is done when it is as long as the window, or when all of its
 * characters are shown and the text ended there. When they are all shown and the
 * text did not end, the window's program goes one step on to read more; the
 * Japanese version keeps the edge of the last tile for that.
 * WAITS: no.
 * Entry: Y is handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y16 TextCountChar(u16 a, u16 y)
{
    inc8(text_line_shown);
    inc8(text_shown_count);
    u8 width = rd8(window_line_chars);
    if (width == rd8(text_line_shown)) {
        return (struct r_a16_y16){ TextNextLine(), y };
    }
    u8 laid = rd8(text_line_count);
    u8 count = laid & 0x7F;
    bool all_shown = count == rd8(text_shown_count);
    struct r_a16_y16 r = { W(HI(a), count), y };
    if (all_shown) {
        if (laid & COUNT_TEXT_ENDED) {
            return (struct r_a16_y16){ TextNextLine(), y };
        }
        inc8(text_step);
#if JP
        r = TextPutTiles(r.a, y);
#endif
    }
    TextCountDone();
    return r;
}

/*
 * @routine C0:13CD TextNextLine
 * WHAT IT DOES: Goes to the start of the next line of the window.
 * HOW: Back to the first column, two rows down; the place in the video RAM is that
 * of the next free tile. The window's program goes one step on.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A.
 */
u16 TextNextLine(void)
{
    set8(text_state, STATE_LINE_FULL);
    wr8(text_column, rd8(text_left_column));
    wr8(text_row, (u8)(rd8(text_row) + 2));
    inc8(text_step);
    u16 to = (u16)(rd16(text_free_tile) * 8 + 0x4000);
    wr16(text_vram_next, to);
    TextStartLine();
    TextCountDone();
    return W(HI(to), 0x48);
}

/*
 * @routine C0:13FC TextCountDone
 * WHAT IT DOES: Nothing: the common end of TextCountChar and TextNextLine.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextCountDone(void)
{
}

/*
 * @routine C0:13FD TextPutTiles
 * WHAT IT DOES: US: puts the next two tiles of the text into the window's map. JP:
 * keeps the part of the last tile that a character already covers.
 * HOW: US: one tile above the other, at the text's place in the window, which moves
 * one column on. JP: a character of 14 dots ends inside a tile, except each
 * fourth; the 32 bytes at the reading place, cut to its 6, 4 or 2 dots, go to
 * number_digits, where the drawing of the next piece of text finds them.
 * WAITS: no.
 * Entry: A and Y are handed on. Exit: the high byte of A, and Y.
 */
struct r_a16_y16 TextPutTiles(u16 a, u16 y)
{
#if JP
    static const u8 covered[4] = { 0x00, 0xFC, 0xF0, 0xC0 };
    enum { TILE_PAIR = 0x20 };

    u8 phase = rd8(text_line_shown) & 3;
    if (phase == 0) {
        return (struct r_a16_y16){ W(HI(a), 0), y };
    }
    wr8(pad_setup_bits, covered[phase]);
    u16 from = rd16(text_dots_from);
    u8 dots = 0;
    for (u16 i = 0; i < TILE_PAIR; i++) {
        dots = rd8(at_pointer + from);
        dots &= rd8(pad_setup_bits);
        wr8(number_digits + i, dots);
        from++;
    }
    set8(text_state, STATE_EDGE_KEPT);
    return (struct r_a16_y16){ W(dots, 0), TILE_PAIR };
#else
    (void)a;
    return (struct r_a16_y16){ put_next_tiles(), y };
#endif
}

#if JP
/*
 * @routine_jp C0:144D TextTakeKana
 * WHAT IT DOES: Cuts one character of 14 dots out of the drawn line for the video RAM.
 * HOW: One routine for each of the four ways a character can lie on its tiles. Two
 * columns less are left of the window's width.
 * WAITS: no.
 * Entry: Y is handed on. Exit: Y.
 */
u16 TextTakeKana(u16 y)
{
    u16 index = (u16)((rd8(text_line_shown) & 3) * 2);
    y = TextTakeKanaTable(index, y);
    dec8(text_columns_left);
    dec8(text_columns_left);
    return y;
}

/* The tile on which a character ends: its own dots stay, the window's
   background comes in for the rest. */
static u16 end_on_tile(u8 own, u8 rest, u16 at)
{
    wr8(text_dot_mask, own);
    TextCutColumn(at);
    wr8(text_dot_mask, rest);
    u16 y = TextFillUpperTile(at);
    return TextFillLowerTile(y);
}

/*
 * @routine_jp C0:1461 TextTakeKanaFirst
 * WHAT IT DOES: Takes the first of four characters: it starts on a tile's edge and
 * ends 6 dots into the second tile.
 * HOW: Four tiles go out, but the reading place moves on by one pair only, so the
 * shared pair goes out again with the next character.
 * WAITS: no.
 * Entry: nothing. Exit: Y.
 */
u16 TextTakeKanaFirst(void)
{
    u16 y = end_on_tile(0xFC, 0x03, 0x20);
    wr16(text_dots_from, (u16)(rd16(text_dots_from) + 0x20));
    wr8(text_vram_words, 0x10);
    TextSetSendSize(0x40);
    return y;
}

/*
 * @routine_jp C0:1496 TextTakeKanaSecond
 * WHAT IT DOES: Takes the second of four characters: it ends 4 dots into a tile.
 * HOW: Six tiles go out; the reading place moves on by two pairs.
 * WAITS: no.
 * Entry: nothing. Exit: Y.
 */
u16 TextTakeKanaSecond(void)
{
    u16 y = end_on_tile(0xF0, 0x0F, 0x40);
    TextReadOnTwoPairs();
    wr8(text_vram_words, 0x20);
    TextSetSendSize(0x60);
    return y;
}

/*
 * @routine_jp C0:14C0 TextTakeKanaThird
 * WHAT IT DOES: Takes the third of four characters: it ends 2 dots into a tile.
 * HOW: Six tiles go out; the reading place moves on by two pairs.
 * WAITS: no.
 * Entry: nothing. Exit: Y.
 */
u16 TextTakeKanaThird(void)
{
    u16 y = end_on_tile(0xC0, 0x3F, 0x40);
    TextReadOnTwoPairs();
    wr8(text_vram_words, 0x20);
    TextSetSendSize(0x60);
    return y;
}

/*
 * @routine_jp C0:14EA TextTakeKanaFourth
 * WHAT IT DOES: Takes the fourth of four characters, which ends on a tile's edge.
 * HOW: Four tiles go out as they are. The odd or even flag of the groups of four
 * changes, and one column is given back of the two counted for a character.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextTakeKanaFourth(void)
{
    TextReadOnTwoPairs();
    wr8(text_vram_words, 0x20);
    u8 group = rd8(window_strip_turn) ^ 1;
    wr8(window_strip_turn, group);
    TextSetSendSize(0x40);
    inc8(text_columns_left);
}

/*
 * @routine_jp C0:1506 TextPutTwoColumns
 * WHAT IT DOES: Puts the next two columns of the text into the window's map.
 * HOW: TextPutTileColumn twice.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A.
 */
u16 TextPutTwoColumns(void)
{
    (void)TextPutTileColumn();
    return TextPutTileColumn();
}

/*
 * @routine_jp C0:1509 TextPutTileColumn
 * WHAT IT DOES: Puts the next two tiles of the text into the window's map.
 * HOW: One above the other, at the text's place in the window, which moves one
 * column on.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A.
 */
u16 TextPutTileColumn(void)
{
    return put_next_tiles();
}

/*
 * @routine_jp C0:153D TextReadOnTwoPairs
 * WHAT IT DOES: Moves the reading place in the drawn line on by two columns.
 * HOW: Adds 64 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextReadOnTwoPairs(void)
{
    wr16(text_dots_from, (u16)(rd16(text_dots_from) + 0x40));
}

/*
 * @routine_jp C0:154C TextCutColumn
 * WHAT IT DOES: Leaves only some of the dots of a column of two tiles.
 * HOW: Masks its 32 bytes at window_tile_buffer with text_dot_mask.
 * WAITS: no.
 * Entry: X the column's offset. Exit: nothing.
 */
void TextCutColumn(u16 x)
{
    for (u8 i = 0; i < 0x20; i++) {
        u8 mask = rd8(text_dot_mask);
        wr8(window_tile_buffer + x, mask & rd8(window_tile_buffer + x));
        x++;
    }
}

/* One byte of the window's background, where the mask lets it through. */
static void add_background(u16 from, u16 to, u8 mask)
{
    u8 dots = mask & rd8(window_background_tiles + from);
    dots |= rd8(window_tile_buffer + to);
    wr8(window_tile_buffer + to, dots);
}

/*
 * @routine_jp C0:155E TextFillUpperTile
 * WHAT IT DOES: Fills the free dots of a column's upper tile with the window's background.
 * HOW: 16 bytes of the pattern at window_pattern_from, masked with text_dot_mask, which is loaded
 * twice each time.
 * WAITS: no.
 * Entry: Y the tile's offset at window_tile_buffer. Exit: Y behind it.
 */
u16 TextFillUpperTile(u16 y)
{
    u16 from = rd16(window_pattern_from);
    for (u8 i = 0; i < 0x10; i++) {
        (void)rd8(text_dot_mask);
        add_background(from, y, rd8(text_dot_mask));
        from++;
        y++;
    }
    return y;
}

/*
 * @routine_jp C0:157C TextFillLowerTile
 * WHAT IT DOES: Fills the free dots of a column's lower tile with the window's background.
 * HOW: 16 bytes of the pattern at window_pattern_from, masked with text_dot_mask.
 * WAITS: no.
 * Entry: Y the tile's offset at window_tile_buffer. Exit: Y behind it.
 */
u16 TextFillLowerTile(u16 y)
{
    u16 from = rd16(window_pattern_from);
    for (u8 i = 0; i < 0x10; i++) {
        add_background(from, y, rd8(text_dot_mask));
        from++;
        y++;
    }
    return y;
}
#endif

/*
 * @routine C0:1431 TextPrepareChar
 * WHAT IT DOES: Makes the next character's tiles ready for the video RAM.
 * HOW: Copies them out of the drawn line, notes where they go, and moves that
 * place on by the words the character takes.
 * WAITS: no.
 * Entry: nothing. Exit: Y.
 */
u16 TextPrepareChar(void)
{
#if JP
    u16 y = TextCopyKana();
    y = TextTakeKana(y);
#else
    u16 y = TextCopyChar();
    TextSizeChar();
#endif
    u16 to = rd16(text_vram_next);
    wr16(window_tiles_vram, to);
    u16 words = rd16(text_vram_words) & 0xFF;
    wr16(text_vram_next, (u16)(words + rd16(text_vram_next)));
    return y;
}

#if JP
/*
 * @routine_jp C0:15B5 TextCopyKana
 * WHAT IT DOES: Copies the part of the drawn line with the next character to where
 * it is sent from.
 * HOW: 28 tiles, of which only the first few go out.
 * WAITS: no.
 * Entry: nothing. Exit: Y.
 */
u16 TextCopyKana(void)
{
    wr8(menu_count_inner, 0x1C);
    return TextCopyTiles(0x9400, rd16(text_dots_from));
}
#endif

#if !JP
/*
 * @routine C0:1450 TextSizeChar
 * WHAT IT DOES: Moves the reading place in the drawn line on by one character and
 * says how much of it goes to the video RAM.
 * HOW: A character is a column of two tiles, 32 bytes, 16 words.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSizeChar(void)
{
    wr16(text_dots_from, (u16)(rd16(text_dots_from) + 0x20));
    TextSetSendSize(0x20);
    wr8(text_vram_words, 0x10);
}

/*
 * @routine C0:146A TextCopyChar
 * WHAT IT DOES: Copies the next character of the drawn line to where it is sent from.
 * HOW: Two tiles.
 * WAITS: no.
 * Entry: nothing. Exit: Y.
 */
u16 TextCopyChar(void)
{
    wr8(menu_count_inner, 2);
    return TextCopyTiles(0x9400, rd16(text_dots_from));
}
#endif

/*
 * @routine C0:1479 TextPrepareLine
 * WHAT IT DOES: Makes a whole line's tiles ready for the video RAM at once.
 * HOW: 56 tiles. A window of kind 2, the one with the money, has its own place in
 * the video RAM and is shorter.
 * WAITS: no.
 * Entry: nothing. Exit: Y.
 */
u16 TextPrepareLine(void)
{
    wr8(menu_count_inner, 0x38);
    u16 y = TextCopyTiles(0x9400, 0x9000);
    wr16(window_tiles_vram, 0x4910);
    wr16(text_vram_next, 0x4910 + 0x01C0);
    wr16(text_vram_words, 0);
    TextSetSendSize(0x0380);
    wr16(text_dots_from, 0x9000);
    if ((rd16(window_kind) & 0xFF) == 2) {
        wr16(window_tiles_vram, 0x4F00);
        TextSetSendSize(0x0200);
    }
    wr8(text_line_shown, 0);
    return y;
}

/*
 * @routine C0:14C6 TextCopyTiles
 * WHAT IT DOES: Copies tiles of 16 bytes in work RAM.
 * HOW: menu_count_inner has their number and is counted down.
 * WAITS: no.
 * Entry: X where to, Y where from. Exit: Y behind the last.
 */
u16 TextCopyTiles(u16 x, u16 y)
{
    do {
        for (u8 i = 0; i < 0x10; i++) {
            wr8(at_pointer + x, rd8(at_pointer + y));
            x++;
            y++;
        }
    } while (dec8(menu_count_inner) != 0);
    return y;
}

/*
 * @routine C0:14DB TextClearTile
 * WHAT IT DOES: Clears one tile of 16 bytes in work RAM.
 * HOW: Eight words.
 * WAITS: no.
 * Entry: X the tile. Exit: X behind it.
 */
u16 TextClearTile(u16 x)
{
    for (u8 i = 0; i < 8; i++) {
        wr16(at_pointer + x, 0);
        x += 2;
    }
    return x;
}

/*
 * @routine C0:1936 TextSetSendSize
 * WHAT IT DOES: Says how many bytes of text go to the video RAM at the next blank.
 * HOW: Stores them at window_tiles_bytes as a word, whatever the caller's width.
 * WAITS: no.
 * Entry: A the bytes. Exit: nothing.
 */
void TextSetSendSize(u16 a)
{
    wr16(window_tiles_bytes, a);
}

/*
 * @routine C0:1BBD WindowPutEmptyTile
 * WHAT IT DOES: Puts the empty tile into the window's map.
 * HOW: Tile 0 for WindowPutTile.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A; X what lay there.
 */
struct r_a16_x16 WindowPutEmptyTile(void)
{
    return WindowPutTile(0);
}

/*
 * @routine C0:1BC0 WindowPutTile
 * WHAT IT DOES: Puts a tile into the window's map at a row and column and asks for
 * the map to go to the screen.
 * HOW: The map has 32 words a row; rows count from 1. The tile's bit $2000, in
 * front of the sprites, is turned round, and is cleared in what is handed back.
 * WAITS: no.
 * Entry: X the tile's word; window_put_row the row, window_put_column the column. Exit: the high
 * byte of A; X what lay there.
 */
struct r_a16_x16 WindowPutTile(u16 x)
{
    enum { IN_FRONT = 0x2000 };

    u8 row = (u8)(rd8(window_put_row) - 1);
    u16 cell = (u16)(row * 32 + rd16(window_put_column));
    u16 at = (u16)(cell * 2 + 0x9C00);
    u16 before = rd16(at_pointer + at);
    wr16(at_pointer + at, x ^ IN_FRONT);
    before = (u16)(before & ~IN_FRONT);
    return (struct r_a16_x16){ TextAskScreenUpdate(0x44), before };
}
