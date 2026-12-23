/* text_font.c: the font: the letters of a line become dots, with a border drawn round them. */
#include <string.h>

#include "menu/text_inside.h"
#include "system/language.h"

/* One tile column of a letter: 16 rows of two planes. */
typedef u8 Column[2][16];

static void add_dots(Column to, int row, int plane, int dots)
{
    to[row / 8][row % 8 * 2 + plane] |= (u8)dots;
}

/* A letter fills the rows 2 to 13 of its 16, so that the border has room. */
enum { FIRST_ROW = 2 };

/* A row of a letter, 8 dots of it: in both planes; and in the first alone in the rows above and below. */
static void add_row_and_border(Column to, int row, int dots)
{
    row += FIRST_ROW;
    add_dots(to, row, 0, dots);
    add_dots(to, row, 1, dots);
    add_dots(to, row - 1, 0, dots);
    add_dots(to, row + 1, 0, dots);
}

/* ---- Japanese ---- */

/*
 * @routine_jp C0:18E2 TextUnpackRows
 * WHAT IT DOES: Fetches the dots of the line's letters: 12 rows of 12 dots each, two rows packed in three bytes.
 */
static void load_kana(LetterRows letters[LINE_LETTERS_MOST])
{
    enum { PAGE_LETTERS = 128, FIRST_CODE = 0x80, FONT_LETTERS = 512, LETTER_BYTES = 18 };

    for (int i = 0; i < LINE_LETTERS; i++) {
        int letter = (text.letters[i] >> 8) * PAGE_LETTERS + (text.letters[i] & 0xFF) - FIRST_CODE;
        const u8 *packed;

        if (letter < 0 || letter >= FONT_LETTERS)
            TextFail("the font has no letter", letter);
        packed = data_at(SET_FONT, (u16)(letter * LETTER_BYTES));
        for (int row = 0; row < FONT_ROWS; row += 2, packed += 3) {
            letters[i][row] = (u16)((packed[0] << 4 | packed[1] >> 4) << 3);
            letters[i][row + 1] = (u16)(((packed[1] & 0x0F) << 8 | packed[2]) << 3);
        }
    }
}

/*
 * @routine C0:15B9 TextBorderUpDown
 * @routine C0:162C TextBorderSides
 * WHAT IT DOES: Draws one letter with a border one dot wide on two columns of tiles.
 */
static void draw_letter(const LetterRows letter, KanaTiles *to)
{
    memset(to, 0, sizeof(*to));
    for (int row = 0; row < FONT_ROWS; row++) {
        int dots = letter[row], beside = dots << 1 | dots >> 1;

        add_row_and_border(to->tile[0], row, dots >> 8);
        add_row_and_border(to->tile[1], row, dots);
        add_dots(to->tile[0], row + FIRST_ROW, 0, beside >> 8);
        add_dots(to->tile[1], row + FIRST_ROW, 0, beside);
    }
}

/* The piece of text goes on from the edge the last one ended on, when it begins inside a tile. */
static void draw_kana(void)
{
    LetterRows rows[LINE_LETTERS_MOST];
    KanaTiles letters[LINE_LETTERS_MOST];

    load_kana(rows);
    for (int i = 0; i < LINE_LETTERS; i++)
        draw_letter(rows[i], &letters[i]);
    TextJoinKana(letters, text.line_shown, text.state.edge_kept ? text.edge : NULL, &text.drawn);
    if (text.line_shown % 4 != 0)
        text.state.edge_kept = false;
}

/* ---- English ---- */

/* The dots of the line's letters: 12 rows of 8 dots each. */
static void load_latin(LetterRows letters[LINE_LETTERS_MOST])
{
    enum { FIRST_CODE = 0x80, FONT_LETTERS = 83 };

    for (int i = 0; i < LINE_LETTERS; i++) {
        int letter = text.letters[i] - FIRST_CODE;

        if (letter < 0 || letter >= FONT_LETTERS)
            TextFail("the font has no letter", letter);
        const u8 *rows = data_at(SET_FONT, (u16)(letter * FONT_ROWS));
        for (int row = 0; row < FONT_ROWS; row++)
            letters[i][row] = rows[row];
    }
}

/*
 * @routine C0:1664 TextDrawLine
 * WHAT IT DOES: Fetches the dots of the line's letters.
 */
void TextLoadLetters(LetterRows letters[LINE_LETTERS_MOST])
{
    if (japanese)
        load_kana(letters);
    else
        load_latin(letters);
}

/*
 * @routine C0:15B9 TextBorderUpDown
 * @routine C0:162C TextBorderSides
 * WHAT IT DOES: Draws the line's letters, a column of tiles each, with a border one dot wide.
 * HOW: The border is the first plane alone. A slip of the original is kept: the last dot of each row comes in at the right edge
 * of the next one's border, from letter to letter too.
 */
static void draw_latin(void)
{
    LetterRows letters[LINE_LETTERS_MOST];
    int leaked = 0;

    load_latin(letters);
    memset(&text.drawn, 0, sizeof(text.drawn));
    for (int i = 0; i < LINE_COLUMNS; i++) {
        for (int row = 0; row < FONT_ROWS; row++) {
            int dots = letters[i][row];

            add_row_and_border(text.drawn.tile[i], row, dots);
            add_dots(text.drawn.tile[i], row + FIRST_ROW, 0, dots << 1 | leaked | dots >> 1);
            leaked = dots & 1;
        }
    }
}

void TextDrawLine(void)
{
    if (japanese)
        draw_kana();
    else
        draw_latin();
}
