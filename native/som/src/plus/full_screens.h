/*
 * full_screens.h: "New Game +": the buttons of the status screen and the two of the skills: one goes on to the next hero, one from the
 * status to the skills and back.
 */
#ifndef SOM_PLUS_FULL_SCREENS_H
#define SOM_PLUS_FULL_SCREENS_H

#include "system/types.h"

bool plus_menu_button(u16 button);      /* does what a held button is for on g.menu_screen; false: it is for what it always was */
void plus_menu_member(int member);      /* the same screen for another hero */
void plus_menu_other_screen(void);      /* from the status to the skills, and back */

#endif
