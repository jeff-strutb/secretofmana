/* menu_call.h: from the field into a hero's ring menu, and what was chosen there begins. */
#ifndef SOM_MENU_CALL_H
#define SOM_MENU_CALL_H

#include "system/flow.h"
#include "system/state.h"

/* The ring of `owner`, asked for by the player of `opener`, then the item, spell or weapon that was chosen in it. */
Progress MenuOpenRing(Actor *opener, Actor *owner);

/* Keeps the sprites' colours before a menu and takes the field's sprites, 64 to 127, out of the half of the palettes that
   the menu uses. Also ScreenKeepColoursFar. */
void ScreenKeepColours(void);

/* ---- between menu_call.c and menu_action_start.c ---- */
void MenuActionStart(void);

#endif
