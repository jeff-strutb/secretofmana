/* ring_owner.h: between ring_owner.c and ring_member.c: who leads whom. */
#ifndef SOM_MENU_RING_OWNER_H
#define SOM_MENU_RING_OWNER_H

#include "menu/ring.h"

void RingFindPad(int hero);             /* ring.player: who leads the hero */
bool RingIsLed(int hero);
void RingPickOther(void);               /* ring.hero: one who is not the opener */

#endif
