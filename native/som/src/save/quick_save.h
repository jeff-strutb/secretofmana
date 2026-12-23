/*
 * quick_save.h: the quick save: one game, held in the middle of whatever goes on, in the file "quick.sav" beside the saved games. The pause
 * menu makes and loads it; docs/som/native/PAUSE.md has the rules.
 *
 * It is the game's whole state (system/kept.h), so it goes on from the very frame. That state has the form this build of the program
 * gives it: another build cannot load it, but still shows what is in it.
 */
#ifndef SOM_QUICK_SAVE_H
#define SOM_QUICK_SAVE_H

#include "save/save.h"

typedef enum QuickSave {
    QUICK_SAVE_NONE,
    QUICK_SAVE_GOOD,
    QUICK_SAVE_FOREIGN          /* of another build, or made with other game data */
} QuickSave;

void quick_save_open(void);             /* once, when the program starts, after data_load() */
QuickSave quick_save_there(void);
const SavedGame *quick_save_shown(void);        /* what is in it, when there is one; its number counts the quick saves */

/* Both in a real update, between two turns of the game and with the sound held. */
bool quick_save_write(void);            /* false: it could not be written */
bool quick_save_load(void);             /* false: it could not be read, and nothing has changed */

#endif
