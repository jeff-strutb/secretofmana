/* text_lines.c: the lines of text a menu screen puts together, and their drawing. */
#include "menu/text_lines.h"

#include "menu/menu_text.h"
#include "system/kept.h"
#include "system/language.h"

/*
 * @routine C7:538F TextPutCode
 * WHAT IT DOES: Adds one byte to the text.
 */
void TextPutCode(MenuText *text, u8 code)
{
    text->codes[text->length++] = code;
}

/*
 * @routine C7:5389 TextPutBlank
 * @routine_jp C7:543D TextPutBlankJp
 * WHAT IT DOES: Adds a blank to the text.
 */
void TextPutBlank(MenuText *text)
{
    TextPutCode(text, MENU_CODE_BLANK);
}

/*
 * @routine C7:5386 TextPutTwoBlanks
 * WHAT IT DOES: Adds two blanks to the text.
 */
void TextPutTwoBlanks(MenuText *text)
{
    TextPutBlank(text);
    TextPutBlank(text);
}

/*
 * @routine C7:538D TextPutLineEnd
 * WHAT IT DOES: Ends the line in the text.
 */
void TextPutLineEnd(MenuText *text)
{
    TextPutCode(text, MENU_CODE_LINE_END);
}

/*
 * @routine C7:59E0 TextPutColumnDouble
 * @routine C7:59E1 TextPutColumn
 * WHAT IT DOES: Adds the code that moves on to a column.
 */
void TextPutColumn(MenuText *text, int column)
{
    TextPutCode(text, MENU_CODE_COLUMN);
    TextPutCode(text, (u8)(japanese ? column : column * 2));
}

static void put_digit(MenuText *text, int digit)
{
    if (japanese)
        TextPutCode(text, MENU_CODE_DIGIT_PAGE);
    TextPutCode(text, (u8)(MENU_CODE_ZERO + digit));
}

/* The digit of a number that counts `unit`, or a blank when the number has none there. */
static void put_digit_or_blank(MenuText *text, int number, int unit)
{
    if (number < unit)
        TextPutBlank(text);
    else
        put_digit(text, number / unit % 10);
}

/*
 * @routine C7:5AFC TextPutSmallNumber
 * @routine C7:5AFF TextPutLastTwoDigits
 * @routine C7:5D17 TextMakeNumber
 * WHAT IT DOES: Adds the last two digits of a number, a blank for a leading zero.
 */
void TextPutSmallNumber(MenuText *text, int number)
{
    put_digit_or_blank(text, number, 10);
    put_digit(text, number % 10);
}

/*
 * @routine C7:5A1E TextPutThreeDigits
 * WHAT IT DOES: Adds the last three digits of a number, blanks for its leading zeros.
 */
void TextPutThreeDigits(MenuText *text, int number)
{
    put_digit_or_blank(text, number, 100);
    TextPutSmallNumber(text, number);
}

/*
 * @routine C7:54DB TextMakeDigits
 * WHAT IT DOES: Turns a number of 24 bits into seven decimal digits.
 */
void TextMakeDigits(u32 number, u8 digits[7])
{
    for (int i = 6; i > 0; i--) {
        digits[i] = (u8)(number % 10);
        number /= 10;
    }
    digits[0] = (u8)(number / 10 << 4 | number % 10);
}

/*
 * @routine C7:54B0 TextPutLongNumber
 * WHAT IT DOES: Adds a number of seven digits to the text, blanks for its leading zeros.
 */
void TextPutLongNumber(MenuText *text, u32 number)
{
    u8 digits[7];
    bool started = false;

    TextMakeDigits(number, digits);
    for (int i = 0; i < 7; i++) {
        started = started || digits[i] != 0 || i == 6;
        if (started)
            put_digit(text, digits[i]);
        else
            TextPutBlank(text);
    }
}

/*
 * @routine C7:5D9A TextDrawLines
 * @routine C7:5D96 TextDrawLinesFar
 * WHAT IT DOES: Draws the text line by line and shows the tiles.
 */
void TextDrawLines(const MenuText *text, int lines, int first_tile, int tiles_apart, int tiles)
{
    /* g.text_pointer stays at the text's end after the menu is gone, and the next frame of a map reads on there, as in the original,
       whose texts stood at one place in memory. A MenuText is its writer's own and gone by then. */
    static KEEP MenuText drawn;

    drawn = *text;
    MenuTextBegin(drawn.codes);         /* a 0 stands behind the last code: the rest of a MenuText is 0 */
    for (int line = 0; line < lines; line++)
        MenuTextLine(first_tile + line * tiles_apart, tiles);
}
