/*
 * actor_death.h: what follows when an actor has lost its last hit point: reward, chest, and all forget it.
 */
#ifndef SOM_ACTOR_DEATH_H
#define SOM_ACTOR_DEATH_H

#include "system/state.h"

void StatusEnemyBeaten(Actor *who);     /* a great enemy whose end has run: reward and chest; the fight is over */
void StatusActorDies(Actor *who);       /* the ailment, the reward of an enemy, the end of all that was on it */

#endif
