/*
 * menu_setup.h: opening the big menus, fading between their screens, the drifting background, the sounds.
 */
#ifndef SOM_MENU_SETUP_H
#define SOM_MENU_SETUP_H

#include "system/flow.h"
#include "system/types.h"

void MenuStart(int opened_for);         /* once for each opening: the background, the frame's tiles, the colours; the
                                           way it was opened, as in data.menu_first_screens, chooses the colours */
void MenuClearBuffers(void);            /* no sprites, an empty tile map */
void MenuBeginScreen(void);             /* before a screen's own set-up: no choices yet, no screen to follow */
void MenuFinishOpen(void);              /* a screen's set-up is over: its counters start */
Progress MenuFadeOut(void);             /* over 8 frames; at once when g.menu_dark */
Progress MenuFadeIn(void);              /* over 9 frames, with a sound on all screens but the first */
void MenuBackgroundDrift(void);         /* once a frame while the menu is open: a dot every fourth frame */
void MenuIdleCount(void);               /* once a frame: leaves the game select screen after 1800 without a button, and
                                           sets g.menu_idled_out, upon which the title starts again */
void MenuFindMember(void);              /* g.menu_player: the player who leads g.menu_character */
void MenuSound(int number);             /* 0 to 8, data.menu_sound_orders */

#endif
