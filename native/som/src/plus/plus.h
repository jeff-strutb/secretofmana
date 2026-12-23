/*
 * plus.h: "New Game +", the game with changes to its fights, magic, things, monsters, controls and pictures, after "Secret of Mana, Turbo".
 *
 * Which of the two games is played is decided when it begins, and a saved game keeps it. The code of a change stands where the rule it
 * changes is, and asks for it by name:
 *
 *     if (plus(PLUS_FASTER_CHARGING))
 *
 * In the game as it was none of them holds but PLUS_REPAIRS. In the other one all of plus/features.inc do: it is one game, and there is nothing
 * to choose.
 */
#ifndef SOM_PLUS_H
#define SOM_PLUS_H

#include "system/types.h"

typedef enum PlusFeature {
#define PLUS_ALWAYS(name) PLUS_##name,
#define PLUS_FIXED(name) PLUS_##name,
#define PLUS_ART(name) PLUS_##name,
#include "plus/features.inc"
#undef PLUS_ALWAYS
#undef PLUS_FIXED
#undef PLUS_ART
    PLUS_FEATURES
} PlusFeature;

bool plus(PlusFeature feature);         /* it holds in the game that is played */
bool plus_game(void);                   /* it is a "New Game +" */

/* A bit for each feature that holds. */
enum { PLUS_WORDS = (PLUS_FEATURES + 31) / 32 };
const u32 *plus_held(void);

void plus_begin(bool with_changes);     /* a new game, or one that is loaded */

void plus_choose_window(void);          /* and the style of the windows is that of a new game */

/* What a saved game keeps: which game it is, and the heroes' second weapons. */
enum { PLUS_BYTES = 9 };
void plus_write(u8 to[PLUS_BYTES]);
void plus_read(const u8 from[PLUS_BYTES]);

#endif
