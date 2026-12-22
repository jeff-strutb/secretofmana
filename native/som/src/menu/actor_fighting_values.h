/*
 * actor_fighting_values.h: attack, defence, elements and critical hits, for actor_values.c.
 */
#ifndef SOM_ACTOR_FIGHTING_VALUES_H
#define SOM_ACTOR_FIGHTING_VALUES_H

#include "system/state.h"
#include "data/data.h"

void StatusWeaponSkill(Actor *who);             /* the level with the weapon in hand; the Mana Sword's strength */
void StatusAttackValues(Actor *who, const WeaponRecord *weapon);
void StatusCriticalChance(Actor *who, const WeaponRecord *weapon);
void StatusHeroElements(Actor *who);
void StatusEnemyElements(Actor *who);
void StatusHeroDefence(Actor *who);

#endif
