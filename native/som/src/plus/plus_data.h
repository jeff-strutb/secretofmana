/*
 * plus_data.h: what "New Game +" changes in the game's data. It has copies of both versions to itself (data.h), and in these the numbers of
 * plus/data_rows.inc, the words of plus/words.inc, the events of plus/events.inc, the animations of plus/scripts.inc and the pictures of
 * game.dat's third part (art.h) are put, as far as their features hold. What plus/repairs.inc puts right holds in the other game as well.
 */
#ifndef SOM_PLUS_DATA_H
#define SOM_PLUS_DATA_H

#include "system/types.h"

/* The data are those of the game that is played, and of its switches: at once, when these have been set, and in every update, since a step
   ahead can set them and is taken back. */
void plus_data_update(void);

/* The animations of plus/scripts.inc: the first step of one. */
typedef enum PlusScript {
#define SCRIPT(name, ...) SCRIPT_##name,
#include "plus/scripts.inc"
#undef SCRIPT
    PLUS_SCRIPTS
} PlusScript;
const u8 *plus_script(PlusScript script);

const u8 *plus_event(bool in_japanese, int number);     /* the first order of an event that is told anew; NULL: it is as it was */

#endif
