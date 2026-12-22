/*
 * pads.h: what the players press, as the game wants it: g.pads_held and g.pads_pressed, BUTTON_ bits of input/controls.h.
 *
 * system/main.c reads keyboard and controllers once an update. The game takes that over only when it calls one of these,
 * where the original read its pads: a press that comes and goes while nobody reads is not noticed, as there.
 */
#ifndef SOM_ENGINE_PADS_H
#define SOM_ENGINE_PADS_H

#include "system/types.h"

/* All three players: held, turned to each one's layout, and what is newly pressed, added to what nobody has taken yet. It
   is also ScreenReadPadsFar and MenuReadPadsDoor: a menu, a ring and a choice in a text call it once in each frame of their
   loops, before they look at g.pads_held. L, R, Start and Select held together leave for the title: ask flow_leaving(). */
void ScreenReadPads(void);
/* The same in a flight and on the map of the world: the player who leads the party gets the first player's place. */
void FlightReadPads(void);
/* The button of the pad that does what `button` does by itself, in the setup a player has chosen in the menu. */
u16 pad_button_for(int player, u16 button);

#endif
