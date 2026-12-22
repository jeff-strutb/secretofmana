/* orbit_enemy.h: the boss with six parts that circle about it. How they circle is in enemy_circler.h. */
#ifndef SOM_ORBIT_ENEMY_H
#define SOM_ORBIT_ENEMY_H

#include "system/state.h"

/* The scripts the code names by itself: data.orbit_scripts. */
enum {
    ORBIT_ACROSS_DOWN, ORBIT_RIGHT, ORBIT_LEFT, ORBIT_ANY_HERO, ORBIT_NEEDS_WELL_HERO
};

/* named by the boss's description */
void EnemyOrbitStart(Actor *a);
const u8 *EnemyOrbitChooseMove(Actor *a);       /* the script of its next move */
const u8 *EnemyOrbitChooseAttack(Actor *a);     /* that of its next attack, NULL for none now */

/* named by its steps */
void EnemyOrbitChase(Actor *a);                 /* each frame of a step: flies after the nearest character, gaining speed */
void EnemyOrbitMakeParts(Actor *a);             /* sends out the six parts, as many as there are free actors */

bool EnemyOrbitPartUpdate(Actor *part);         /* state routine of a part; true when it is to go */

#endif
