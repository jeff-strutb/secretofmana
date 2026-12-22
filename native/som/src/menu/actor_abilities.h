/*
 * actor_abilities.h: the five abilities (strength, agility, constitution, intelligence, wisdom), for actor_values.c and
 * party_records.c.
 */
#ifndef SOM_ACTOR_ABILITIES_H
#define SOM_ACTOR_ABILITIES_H

#include "system/state.h"
#include "data/data.h"

void StatusHeroAbilities(Actor *who);           /* from the table of levels, with the most points and next_level_at */
void StatusEnemyAbilities(Actor *who);          /* from data.enemies, with defence, family and the rest */
void StatusWeaponBonuses(Actor *who, const WeaponRecord *weapon);
void StatusArmourBonuses(Actor *who);
void StatusLimitAbilities(Actor *who);          /* 1 to 99 each */
void StatusLimitDefence(Actor *who);            /* 999 and 99 percent */

#endif
