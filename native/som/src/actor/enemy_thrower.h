/* enemy_thrower.h: the great enemy in two forms that throws a missile which steers itself. All are named by the data. */
#ifndef SOM_ACTOR_ENEMY_THROWER_H
#define SOM_ACTOR_ENEMY_THROWER_H

#include "system/state.h"

/* The scripts the code names by itself: data.thrower_scripts. */
enum {
    THROWER_NEAR_SELDOM, THROWER_NEAR_OFTEN, THROWER_FAR_SPELL, THROWER_FAR_THROW, THROWER_MIDDLE
};

void EnemyThrowerStart(Actor *a);
const u8 *EnemyThrowerChooseMove(Actor *a);     /* the script */
const u8 *EnemyThrowerChooseAttack(Actor *a);   /* the script, NULL for no attack now */
void EnemyThrowerThrow(Actor *a);               /* sends the missile out, if an actor is free */

#endif
