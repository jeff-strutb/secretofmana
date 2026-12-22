/* ring_buttons.h: what the buttons do while a ring stands still, and what a press on an entry does. */
#ifndef SOM_MENU_RING_BUTTONS_H
#define SOM_MENU_RING_BUTTONS_H

#include "menu/ring.h"

void RingTurn(void);                    /* left and right */
void RingUpDown(void);                  /* up and down: the ring before or after */

/* The other buttons. RING_GOES_ON: the menu's frame goes on; ring.stays_open and g.menu_action say whether it closes. */
RingResult RingButtonsMember(void);     /* in a hero's menu: also the one that goes to the next hero */
RingResult RingButtons(void);

/* What the entry at the top stands for is done: a trade, an item, a spell, a setting, a pick of gear. */
RingResult RingPress(void);

void RingCallOff(void);                 /* the choice ends with nothing done and the menu stays open */
bool RingCheckMagicPoints(int cost);    /* the hero shown is free to cast and has the points */

#endif
