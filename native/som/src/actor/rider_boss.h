/* rider_boss.h: the boss with a loose part that rides on it. The part is the second part of enemy_two_part.h. */
#ifndef SOM_RIDER_BOSS_H
#define SOM_RIDER_BOSS_H

#include "system/state.h"

/* The scripts the code names by itself: data.rider_scripts. */
enum {
    RIDER_FAR, RIDER_ANY_SIDE, RIDER_ANGRY_FAR, RIDER_ANGRY_ANY_SIDE, RIDER_STRUCK, RIDER_ANGRY_STRUCK
};

/* named by the boss's description */
void EnemyRiderStart(Actor *a);
const u8 *EnemyRiderChooseMove(Actor *a);       /* the script of its next move */
const u8 *EnemyRiderChooseAttack(Actor *a);     /* that of its next attack, NULL for none now */
const u8 *EnemyRiderHitScript(Actor *a);        /* the script when it was struck */

/* Movement of a second part, set by EnemySecondPartStart: on its boss (boss.owner), 8 dots higher on the screen. */
void EnemyRiderPartFollow(Actor *part);

#endif
