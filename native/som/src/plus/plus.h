/*
 * plus.h: "New Game +", the game with changes to its fights, magic, things, monsters, controls and pictures, after "Secret of Mana, Turbo".
 *
 * Which of the two games is played is decided when it begins, and a saved game keeps it. The code of a change stands where the rule it
 * changes is, and asks for it by name:
 *
 *     if (plus(PLUS_FASTER_CHARGING))
 *
 * In the game as it was none of them holds but PLUS_REPAIRS. In the other one those that plus/features.inc calls fixed always do, and the
 * switches as the player has set them in the pause menu, where one can be changed at any time: so nothing may be kept that was worked out
 * from one.
 */
#ifndef SOM_PLUS_H
#define SOM_PLUS_H

#include "system/types.h"

typedef enum PlusFeature {
#define PLUS_PART(english, in_japanese)
#define PLUS_ALWAYS(name) PLUS_##name,
#define PLUS_FIXED(name) PLUS_##name,
#define PLUS_ART(name) PLUS_##name,
#define PLUS_SWITCH(name, english, in_japanese) PLUS_##name,
#include "plus/features.inc"
#undef PLUS_PART
#undef PLUS_ALWAYS
#undef PLUS_FIXED
#undef PLUS_ART
#undef PLUS_SWITCH
    PLUS_FEATURES
} PlusFeature;

bool plus(PlusFeature feature);         /* it holds in the game that is played */
bool plus_game(void);                   /* it is a "New Game +" */

/* A bit for each feature that holds. */
enum { PLUS_WORDS = (PLUS_FEATURES + 31) / 32 };
const u32 *plus_held(void);

void plus_begin(bool with_changes);     /* a new game: the switches are as at first */

void plus_choose_window(void);          /* and the style of the windows is that of a new game */

/* The switches, by their order in features.inc. */
int plus_switches(void);
bool plus_switch_on(int number);
void plus_switch_set(int number, bool on);
/* All of them, a bit for each: in a network game the host tells them for every step (system/step.h), and each machine sets its own by that. */
enum { PLUS_SWITCH_BYTES = 6 };
void plus_switches_tell(u8 to[PLUS_SWITCH_BYTES]);
void plus_switches_follow(const u8 from[PLUS_SWITCH_BYTES]);
const char *plus_switch_name(int number);
const char *plus_switch_part(int number);       /* the heading of its list */

/* What a saved game keeps of them. */
enum { PLUS_BYTES = 9 };                         /* with the heroes' second weapons */
void plus_write(u8 to[PLUS_BYTES]);
void plus_read(const u8 from[PLUS_BYTES]);

#endif
