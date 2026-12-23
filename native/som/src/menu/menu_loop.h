/* menu_loop.h: the menus that take the whole screen, and the loop they all run in. */
#ifndef SOM_MENU_MENU_LOOP_H
#define SOM_MENU_MENU_LOOP_H

#include "system/flow.h"

/* The ways into the menus. Each opens a screen first (data.menu_first_screens). */
typedef enum MenuDoor {
    MENU_NAME,                          /* spelling a character's name */
    MENU_STATUS, MENU_WEAPON_SKILLS, MENU_ACTION_GRID, MENU_CONTROLLERS, MENU_WINDOW,  /* the ring of settings, from its third entry on */
    MENU_CHOOSE_GAME,                   /* behind the title */
    MENU_SAVE
} MenuDoor;

/* Runs a menu from the picture it replaces to the end. `member` is the character to be named, 0 to 2, and matters
   for MENU_NAME alone; a new game begun at MENU_CHOOSE_GAME names the hero, 0. */
Progress MenuRun(MenuDoor door, int member);
bool MenuTakesName(void);               /* the screen where a name is entered is open, or about to show */

#endif
