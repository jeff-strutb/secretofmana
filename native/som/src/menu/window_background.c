/* window_background.c: the window's background pattern behind the drawn text, and the wide Japanese letters on tiles. */
#include "menu/window_background.h"

#include "data/data.h"
#include "system/state.h"

/*
 * @routine C0:159E WindowFindPattern
 * WHAT IT DOES: Finds the background pattern chosen for the window skin in use.
 */
const u8 *WindowFindPattern(void)
{
    enum { PATTERN_BYTES = 128 };

    return data.window_background_tiles + g.skin_backgrounds[g.window_skin] * PATTERN_BYTES;
}

/*
 * @routine C0:1539 TextFillTilePair
 * WHAT IT DOES: Puts the background behind a tile. A dot is free where the first plane has none, for the letters' border has
 * it too.
 */
static void fill_tile(const u8 text[16], const u8 *pattern, u8 filled[16])
{
    for (int row = 0; row < 16; row += 2) {
        u8 empty = (u8)~text[row];

        filled[row] = text[row] | (empty & pattern[row]);
        filled[row + 1] = text[row + 1] | (empty & pattern[row + 1]);
    }
}

/*
 * @routine C0:14EB TextFillBackground
 * @routine C0:151A TextFillUpperTiles
 * @routine C0:1521 TextFillLowerTiles
 * @routine C0:1526 TextFillTiles
 * WHAT IT DOES: Puts the window's background pattern behind the drawn line. Every tile gets the pattern's first.
 */
void TextFillBackground(const LineTiles *text, LineTiles *filled)
{
    const u8 *pattern = WindowFindPattern();

    for (int column = 0; column < LINE_COLUMNS; column++) {
        for (int half = 0; half < 2; half++)
            fill_tile(text->tile[column][half], pattern, filled->tile[column][half]);
    }
}

#if JP
/*
 * @routine_jp C0:17C0 TextJoinKanaShifted
 * @routine_jp C0:1788 TextJoinKanaPlain
 * @routine_jp C0:17E6 TextShiftDots
 * WHAT IT DOES: Lays down one letter whose dots move left by `places`; those that go over the edge are added to the
 * column before.
 */
static void lay_kana(const KanaTiles *letter, int places, LineTiles *line, int column)
{
    for (int side = 0; side < 2; side++, column++) {
        for (int half = 0; half < 2; half++) {
            for (int i = 0; i < 16; i++) {
                int dots = letter->tile[side][half][i] << places;

                line->tile[column][half][i] = (u8)dots;
                if (column > 0)
                    line->tile[column - 1][half][i] |= (u8)(dots >> 8);
            }
        }
    }
}

/*
 * @routine_jp C0:1706 TextJoinKanaFirst
 * @routine_jp C0:1736 TextJoinKana
 * @routine_jp C0:179B TextJoinKanaBy2
 * @routine_jp C0:17A4 TextJoinKanaBy4
 * @routine_jp C0:17AD TextJoinKanaBy6
 * WHAT IT DOES: Lays the 16 letters of a piece of text side by side on tiles.
 * HOW: A letter is 14 dots wide and is drawn on 16, so the first of four starts on a tile's edge and the others move left
 * by 2, 4 and 6 dots. The last column of the fourth is then empty, and the next letter starts on it.
 */
void TextJoinKana(const KanaTiles letters[16], int shown, const u8 edge[2][16], LineTiles *line)
{
    int column = 0;

    if (shown % 4 != 0 && edge != NULL) {
        for (int half = 0; half < 2; half++) {
            for (int i = 0; i < 16; i++)
                line->tile[0][half][i] = edge[half][i];
        }
        column = 1;
    }
    for (int i = 0; i < 16; i++) {
        int way = (shown + i) % 4;

        lay_kana(&letters[i], way * 2, line, column);
        column += way == 3 ? 1 : 2;
    }
}
#endif
