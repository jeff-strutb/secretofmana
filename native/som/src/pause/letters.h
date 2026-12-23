/*
 * letters.h: the game's own letters, for words that are not in its data: the pause menu's, the notices' and those for touch.
 *
 * Words are written in UTF-8. The American font has the capitals, the small letters, the digits and . , / ' : - % ! & ? ( ) with four
 * arrows; the Japanese one has those capitals, digits and arrows, kana, and the few other signs that letters.c names.
 */
#ifndef SOM_PAUSE_LETTERS_H
#define SOM_PAUSE_LETTERS_H

#include "system/types.h"
#include "system/language.h"

enum { LETTER_DOWN = 12 };
#define LETTER_ACROSS (japanese ? 12 : 8)

/* The next letter's dots, a row each with the leftmost in the highest of LETTER_ACROSS bits, and how far it is to the letter after it.
   Moves `s` on; false at the end, where nothing is given. A sign the font does not have is a blank. */
bool letter_next(const char **s, u16 rows[LETTER_DOWN], int *step);

bool letter_is_there(const char *s);            /* the font has the first sign of `s` */

/* The other way: the next letter as a text of the game's own has it, one code or two. Moves `s` on; returns how many. */
int letter_codes(const char **s, u8 codes[2]);
int letter_codes_in(bool in_japanese, const char **s, u8 codes[2]);

/* A text of the game's own, a hero's name or a place's, for letter_next(): up to a 0 or the end of its codes. Each letter becomes a sign of
   three bytes that stands for its place in the font; what does not fit into `size` is left out. */
void letters_of_game(const u8 *text, int codes, char *signs, int size);

#endif
