/* text_lines.h: the lines of text a menu screen puts together and draws: the save slots, the status, the skills. */
#ifndef SOM_TEXT_LINES_H
#define SOM_TEXT_LINES_H

#include "system/types.h"
#include "system/language.h"

/* Codes of the text that the screens put down one by one. A Japanese digit has the page of the digits before it. */
enum {
    MENU_CODE_END = 0x00,
    MENU_CODE_COLUMN = 0x5C,                    /* the column follows */
    MENU_CODE_DIGIT_PAGE = 0x60,                /* Japanese */
    MENU_CODE_LINE_END = 0x7F
};
#define MENU_CODE_BLANK (japanese ? 0xFF : 0x80)
#define MENU_CODE_ZERO (japanese ? 0x80 : 0xB5)
#define MENU_CODE_SLASH (japanese ? 0xF8 : 0xC1)

/* A text on its way together: `MenuText text = { 0 };`, then only what the TextPut routines add, so that a 0 always
   stands behind it. Room for more than the longest text of any screen. */
typedef struct MenuText {
    int length;
    u8 codes[1024];
} MenuText;

void TextPutCode(MenuText *text, u8 code);
void TextPutBlank(MenuText *text);
void TextPutTwoBlanks(MenuText *text);
void TextPutLineEnd(MenuText *text);
/* goes on at a column. The American columns are half as wide; both versions count in the wide ones here */
void TextPutColumn(MenuText *text, int column);
/* the last two or three digits of a number, blanks for its leading zeros, "0" for 0 */
void TextPutSmallNumber(MenuText *text, int number);
void TextPutThreeDigits(MenuText *text, int number);
/* a number of 24 bits as seven digits, blanks for its leading zeros */
void TextPutLongNumber(MenuText *text, u32 number);

/* The seven digits of a number of 24 bits, highest first. From ten million on the first is more than 9: the ten millions
   times 16 and the millions. */
void TextMakeDigits(u32 number, u8 digits[7]);

/* Draws the text's first `lines` lines, `tiles` tiles each: the first line to `first_tile` of TILES_MENU, each other one
   `tiles_apart` further on. */
void TextDrawLines(const MenuText *text, int lines, int first_tile, int tiles_apart, int tiles);

#endif
