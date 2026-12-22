/* text_start.h: the menus that are opened from outside the field: the choice of a game behind the title, and the saving. */
#ifndef SOM_TEXT_START_H
#define SOM_TEXT_START_H

#include "system/flow.h"

/* A part of the game (FlowPart): shows the saved games and starts the chosen one. When the menu was left untouched too
   long (g.menu_idled_out), the title starts again. */
Progress MenuTitleChoice(void);

/* Opens the menu for saving; `map` is where the saved game will go on. */
Progress SaveMenuOpen(int map);

#endif
