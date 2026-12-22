/* menu_text.h: a menu screen's texts: the letters of its lines as tiles of double width, and the labels on the map. */
#ifndef SOM_MENU_TEXT_H
#define SOM_MENU_TEXT_H

#include "data/data.h"
#include "system/types.h"

/* The menus' fixed words: data_at(SET_MENU_TEXTS, data.menu_words[...]), each up to a 0. */
typedef enum MenuWord {
    MENU_WORD_LEVEL, MENU_WORD_HP, MENU_WORD_MP, MENU_WORD_EXPERIENCE, MENU_WORD_NEXT_LEVEL, MENU_WORD_MANA_POWER,
    MENU_WORD_MONEY, MENU_WORD_GP, MENU_WORD_TYPE, MENU_WORD_ORBS, MENU_WORD_STROKE,
    MENU_WORDS
} MenuWord;

/* ---- a whole screen: g.menu_screen, with the help text g.help_text ---- */
void MenuDrawScreen(void);              /* the tiles of all its texts, then its map */
void MenuDrawMap(void);                 /* the map alone, built anew in g.menu_tilemap and shown */
void TextMakeMemberName(void);          /* the name of g.menu_character on the skill screens */

/* ---- line by line ---- */
/* Begins a text; it must stay where it is until another begins: the text machine looks at its end once more after the menu. */
void MenuTextBegin(const u8 *text);
/* Reads the next line, up to 32 letters (16 Japanese ones), makes its tiles and shows `tiles` of them from the tile
   `first_tile` of TILES_MENU on. Returns how many letters it has; a letter takes two tiles, a Japanese one four.
   g.menu_text_ended is set once a byte below 0x5F was met: also by the code of a name or a column, as in the original,
   so only a text without codes can be gone through until it is set. */
int MenuTextLine(int first_tile, int tiles);

/* ---- the frame of the menus' windows ---- */
void TextLoadFrameTiles(void);          /* its 28 tiles, widened, to the front of TILES_MENU */
/* Makes `count` tiles of 4 colours twice as wide: two tiles for each, left and right. */
void TextWidenFrameTiles(const u8 *tiles, int count, u8 *wide);

#endif
