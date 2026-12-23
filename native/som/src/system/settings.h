/*
 * settings.h: what the player has chosen in the pause menu, in one file, "options", beside the saved games: full screen or a window,
 * what the buttons are bound to (input/bindings.h), and which buttons are on a touch screen.
 */
#ifndef SOM_SYSTEM_SETTINGS_H
#define SOM_SYSTEM_SETTINGS_H

#include "system/types.h"

void settings_open(void);               /* once, in init() */
void settings_save(void);

/* Full screen until the player chooses a window. A change made by the system's own keys or menu is kept as well. */
bool full_screen_offered(void);         /* false where the window cannot change */
bool full_screen_on(void);
void full_screen_set(bool on);
void full_screen_update(void);          /* in every update */

/* On a touch screen: the console's buttons everywhere, in place of controls that go by what the game does. */
bool console_buttons_on(void);
void console_buttons_set(bool on);

#endif
