/* ring_touch.h: a finger on a ring menu. */
#ifndef SOM_MENU_RING_TOUCH_H
#define SOM_MENU_RING_TOUCH_H

#include "menu/ring.h"

/* From RingReadPad(): the buttons that what was touched comes to in this frame. A tapped target is chosen already. */
u16 RingTouchPad(void);
bool RingTouchTurns(void);              /* the ring goes with a finger, or to the entry it was left for */
void RingTouchSpin(void);               /* and by so much in this frame, before the ring is drawn */
int RingTouchHero(void);                /* the hero whose face was touched, if the ring can go to him; -1: none */

#endif
