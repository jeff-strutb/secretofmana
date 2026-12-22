/* pouncer_boss.h: the boss that leaps up and comes down on a character. Its two loose parts are in side_parts.h. */
#ifndef SOM_POUNCER_BOSS_H
#define SOM_POUNCER_BOSS_H

#include "system/state.h"

/* The scripts the code names by itself: data.pouncer_scripts. */
enum {
    POUNCER_SECOND_MOVE, POUNCER_PLAIN, POUNCER_NO_WALL, POUNCER_FROM_BELOW, POUNCER_SECOND_ATTACK,
    POUNCER_CLOSE
};

/* named by the boss's description */
void EnemyPouncerStart(Actor *a);
const u8 *EnemyPouncerChooseMove(Actor *a);     /* the script of its next move */
const u8 *EnemyPouncerChooseAttack(Actor *a);   /* that of its next attack; there always is one */
const u8 *EnemyPouncerHitScript(Actor *a);      /* the script when it was struck */

/* named by its steps */
void EnemyPouncerLeap(Actor *a);                /* movement: up and down, and across the ground */
bool EnemyPouncerOutOfSight(Actor *a);          /* condition: 512 dots high or more */
void EnemyPouncerPin(Actor *a);                 /* puts the character it is after under it and holds him */
void EnemyPouncerMarkBothHit(Actor *a);         /* the two of them count as having struck each other already */

#endif
