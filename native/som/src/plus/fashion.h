/* fashion.h: "New Game +": the heroes wear the colours of their armour. A helmet, a piece of body armour and an accessory for the arms each
   have a light, a middle and a dark colour in their icon, and these take the places of the clothes' own. */
#ifndef SOM_PLUS_FASHION_H
#define SOM_PLUS_FASHION_H

#include "system/state.h"

enum { HERO_COLOURS = 15 };

/* The 15 colours of a hero, `who` 0 to 2, in this armour; for one who does not change his looks, the plain ones. */
void plus_dress(u16 colours[HERO_COLOURS], int who, const u8 armour[3]);
/* Over these, or those of another body: skin and hair of one who is poisoned. */
void plus_look_poisoned(u16 colours[HERO_COLOURS], int who);
/* He has put something on or taken it off. */
void plus_dress_anew(Actor *hero);

#endif
