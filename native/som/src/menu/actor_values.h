/*
 * actor_values.h: an actor's fighting values, worked out from its level, its weapon, its armour and the magic on it.
 */
#ifndef SOM_ACTOR_VALUES_H
#define SOM_ACTOR_VALUES_H

#include "system/state.h"

/* of data.weapons: the ninth sword, and the one the Mana Magic makes of any sword */
enum { WEAPON_BEST_SWORD = 0x11, WEAPON_MANA_SWORD = 0xBE };

void StatusActorUpdate(Actor *who);                     /* works them out anew; to be called after any change of the above */
void StatusEnemyUpdate(Actor *who);                     /* for an enemy just set up: notes what it is, then the same, and
                                                           its look is to be made anew */
void StatusActorSetWeapon(Actor *who, u8 weapon);       /* a great enemy strikes with another entry of data.boss_weapons */

#endif
