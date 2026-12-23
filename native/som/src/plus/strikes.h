/*
 * strikes.h: "New Game +": each weapon has more than one plain blow, and which of them a player strikes goes by the direction he holds.
 * What it does to an enemy goes by the weapon.
 */
#ifndef SOM_STRIKES_H
#define SOM_STRIKES_H

#include "system/state.h"

bool plus_strikes(const Actor *hero);           /* this plain blow goes by the directions, not by ObjectChooseAttack() */
void plus_strike(Actor *hero);                  /* chooses it: his animation, or one of plus/scripts.inc */
const u8 *plus_strike_script(Actor *a);         /* the first step of that one, while he strikes with it; else NULL */
bool plus_strike_rains(const Actor *hero);      /* his arrows come down from above */
bool plus_strike_quick(const Actor *hero);      /* his boomerang turns round at the first hit */

/* An actor has been struck: how much of a blow he takes without falling, when it is `most` as a rule. What a hero struck with can make it
   less, and turn the one who falls. */
u16 plus_falls_above(Actor *struck, u16 damage, u16 most);

#endif
