/*
 * language.h: the language of the game's texts, English or Japanese, which the player changes in the pause menu while the game goes on.
 *
 * The rules, the maps, the events and all who live there are the American version's in both. The Japanese texts, letters and screens
 * come from the other cartridge (data/languages.inc says which parts, data/event_texts.inc what is said in the events), and the code
 * that sets them out asks `japanese`.
 */
#ifndef SOM_SYSTEM_LANGUAGE_H
#define SOM_SYSTEM_LANGUAGE_H

#include "system/types.h"

extern bool japanese;                   /* the language of now; it changes at the start of a step and never within one */

void language_open(bool to_japanese);   /* once, with what the player chose last time, after data_load() */
bool language_offered(void);            /* false where game.dat has the English texts alone */
bool language_wanted(void);             /* what the player chose: true for Japanese */
void language_want(bool to_japanese);

/* In every step, before the game's turn. It turns to the language that is wanted as soon as nothing of the old one is half read; the page of
   a talk that waits for a button is said again. In a network game the host's wish counts for all, as the texts are part of the game. */
void language_update(bool to_japanese);
void language_turn(bool to_japanese);   /* at once: nothing of the game is on the screen, or it begins anew */
/* While the pause menu holds the game: what is wanted shows in the menu at once. */
void language_show(void);

bool language_of_game(void);            /* what the texts of the game that is held are in */
void language_loaded(bool was_japanese);        /* a quick save has been loaded, whose texts are in this one */

#endif
