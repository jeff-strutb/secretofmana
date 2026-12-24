/* start_screen.h: the choice behind the title: a new game, a "New Game +", a game of somebody else on the network, or a saved one. */
#ifndef SOM_MENU_START_SCREEN_H
#define SOM_MENU_START_SCREEN_H

#include "system/types.h"

typedef enum StartChoice { START_NEW, START_PLUS, START_JOIN, START_FILE } StartChoice;     /* g.menu_choice on MENU_SCREEN_GAME_SELECT */

/* The original's screen has two choices, one above the other. Ours takes the place of its words and windows, in the same form
   (menu/window.h); it has no labels. */
const u8 *StartScreenWords(void);
const u8 *StartScreenWindows(void);

/* Where the cursor goes from a choice: to the one beside it, or to the other row. Without a saved game not to the files; the same choice if
   there is no other. */
int StartScreenBeside(int choice, bool other_row, bool with_files);

/* "Join Game" is chosen: the screen stays, and the page of the games comes over it (pause/games.h). */
void StartScreenJoin(void);
bool StartScreenJoins(void);            /* once after each time */

#endif
