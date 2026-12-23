/* text_typing.c: the letters come on the screen one by one: their tiles, and their places in the window's map. */
#include <string.h>

#include "menu/text_inside.h"
#include "video/video.h"
#include "system/language.h"

/*
 * @routine C0:1BC0 WindowPutTile
 * @routine C0:1BBD WindowPutEmptyTile
 * HOW: Every tile lies in front of the sprites, unless its word says so already: that bit is turned over, and is not in what is
 * handed back.
 */
u16 WindowPutTile(int row, int column, u16 tile)
{
    enum { IN_FRONT = 0x2000, COLUMNS = 32 };
    u16 *cell = &g.window_map[(row - 1) * COLUMNS + column];
    u16 before = *cell & (u16)~IN_FRONT;

    *cell = tile ^ IN_FRONT;
    TextAskScreenUpdate((TextStatus){ .update = true, .map_changed = true });
    return before;
}

/*
 * @routine C0:13CD TextNextLine
 * WHAT IT DOES: The text goes on at the start of the next line, two rows further down.
 */
void TextNextLine(void)
{
    text.state.line_full = true;
    text.column = text.left_column;
    text.row += 2;
    text.next_tile = g.text_free_tile;
    TextStartLine();
}

/*
 * @routine C0:13FD TextPutTiles
 * @routine_jp C0:1509 TextPutTileColumn
 * @routine_jp C0:1506 TextPutTwoColumns
 * WHAT IT DOES: The next tiles of the text come into the window's map, columns of two.
 */
static void put_columns(int columns)
{
    for (; columns > 0; columns--) {
        WindowPutTile(text.row, text.column, g.text_free_tile++);
        WindowPutTile(text.row + 1, text.column, g.text_free_tile++);
        text.column++;
    }
}

/* Four letters of 14 dots lie on seven columns. The first three of them end inside a tile, with so many of its dots. */
static const u8 own_dots[4] = { 0x00, 0xFC, 0xF0, 0xC0 };

/* The next piece of text goes on inside the tile this one ends on, so that its letters' dots are kept. (TextPutTiles as the
   Japanese version has it; what the American one does is in put_columns.) */
static void keep_edge(void)
{
    int place = text.line_shown % 4;

    if (place == 0)
        return;
    for (int half = 0; half < 2; half++) {
        for (int i = 0; i < 16; i++)
            text.edge[half][i] = text.drawn.tile[text.reading_column][half][i] & own_dots[place];
    }
    text.state.edge_kept = true;
}

/*
 * @routine C0:13A3 TextCountChar
 * WHAT IT DOES: Counts a letter that is shown; true when all that was read is shown.
 * HOW: The line is over when it is as long as the window, or when the text ended there.
 */
static bool count_letter(void)
{
    text.line_shown++;
    text.shown_count++;
    if (text.line_shown == text.line_letters) {
        TextNextLine();
        return true;
    }
    if (text.shown_count != text.count)
        return false;
    if (text.line_ends) {
        TextNextLine();
        return true;
    }
    if (japanese)
        keep_edge();
    return true;
}

/*
 * @routine C0:13A0 TextShowNextChar
 * @routine_jp C0:13A0 TextShowNextKana
 * WHAT IT DOES: The next letter comes into the window's map. Of four Japanese ones the first three need two more columns.
 */
static bool show_letter(void)
{
    put_columns(japanese && text.line_shown % 4 != 3 ? 2 : 1);
    return count_letter();
}

/*
 * @routine_jp C0:154C TextCutColumn
 * @routine_jp C0:155E TextFillUpperTile
 * @routine_jp C0:157C TextFillLowerTile
 * WHAT IT DOES: Leaves a letter's own dots in the column it ends on, and the window's background in the rest.
 */
static void end_column(u8 column[2][16], u8 own)
{
    const u8 *pattern = WindowFindPattern();

    for (int half = 0; half < 2; half++) {
        for (int i = 0; i < 16; i++)
            column[half][i] = (u8)((column[half][i] & own) | (pattern[i] & ~own));
    }
}

/*
 * @routine C0:1431 TextPrepareChar
 * @routine_jp C0:15B5 TextCopyKana
 * @routine_jp C0:144D TextTakeKana
 * @routine_jp C0:1461 TextTakeKanaFirst
 * @routine_jp C0:1496 TextTakeKanaSecond
 * @routine_jp C0:14C0 TextTakeKanaThird
 * @routine_jp C0:14EA TextTakeKanaFourth
 * @routine_jp C0:153D TextReadOnTwoPairs
 * WHAT IT DOES: Shows the tiles of the next letter.
 * HOW: The tile two letters share is shown with each of them. The first of four begins on the edge of a tile, so that the next one
 * begins a column on; the others move on by two.
 */
static void show_kana(void)
{
    int place = text.line_shown % 4;
    int columns = place == 1 || place == 2 ? 3 : 2;
    int moves_on = place == 0 ? 1 : 2;
    u8 tiles[3][2][16];

    memcpy(tiles, text.drawn.tile[text.reading_column], (size_t)columns * sizeof(tiles[0]));
    if (place != 3)
        end_column(tiles[columns - 1], own_dots[place + 1]);
    video_tiles(TILES_TEXT, text.next_tile, tiles, columns * 2);
    text.reading_column += moves_on;
    text.next_tile += moves_on * 2;
}

/*
 * @routine C0:1431 TextPrepareChar
 * @routine C0:146A TextCopyChar
 * @routine C0:1450 TextSizeChar
 * WHAT IT DOES: Shows the two tiles of the next letter.
 */
static void show_latin(void)
{
    video_tiles(TILES_TEXT, text.next_tile, text.drawn.tile[text.reading_column], 2);
    text.reading_column++;
    text.next_tile += 2;
}

bool TextShowNextLetter(void)
{
    if (japanese)
        show_kana();
    else
        show_latin();
    return show_letter();
}

/*
 * @routine C0:1197 TextShowWholeLine
 * @routine C0:1479 TextPrepareLine
 * WHAT IT DOES: Shows all the letters of a line in one frame. The money's window has tiles of its own, and is shorter.
 */
void TextShowWholeLine(void)
{
    enum { MONEY_TILES = 32, LINE_TILES = LINE_COLUMNS * 2 };

    if (text.kind == WINDOW_MONEY)
        video_tiles(TILES_TEXT, TILE_MONEY_LETTERS, text.drawn.tile, MONEY_TILES);
    else
        video_tiles(TILES_TEXT, TILE_LETTERS, text.drawn.tile, LINE_TILES);
    text.next_tile = TILE_LETTERS + LINE_TILES;
    text.reading_column = 0;
    text.line_shown = 0;
    while (!show_letter())
        ;
}
