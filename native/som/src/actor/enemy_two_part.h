/* enemy_two_part.h: the great enemy with a second part that is an actor of its own. The boss with the rider
 * (rider_boss.c) gets angry in the same way and has the same second part. */
#ifndef SOM_ACTOR_ENEMY_TWO_PART_H
#define SOM_ACTOR_ENEMY_TWO_PART_H

#include "system/state.h"

/* boss.mode of both: 0, or this once half the hit points are lost. */
enum { ENEMY_ANGRY = 8 };

/* The scripts the code names by itself: data.two_part_scripts. */
enum {
    TWO_PART_FAR, TWO_PART_ANGRY_FAR, TWO_PART_STRUCK, TWO_PART_ANGRY_STRUCK
};

/* What the second part keeps for itself; boss.owner is its enemy. */
typedef struct __attribute__((may_alias)) EnemySecondPartOwn {
    u16 step_seen;              /* step its enemy was playing when it was last looked at */
    u16 direction_seen;         /* direction the enemy looked in then */
} EnemySecondPartOwn;
_Static_assert(sizeof(EnemySecondPartOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline EnemySecondPartOwn *second_part_own(Actor *a) { return (EnemySecondPartOwn *)&a->boss.own; }

bool EnemyTwoPartGetAngry(Actor *a);    /* makes it angry if it has lost half its hit points; true if it is angry now */
bool EnemySecondPartUpdate(Actor *a);   /* the second part's state routine, for ActorMake; true when it is over */

/* named by the data */
void EnemyTwoPartStart(Actor *a);
const u8 *EnemyTwoPartChooseMove(Actor *a);     /* the script */
const u8 *EnemyTwoPartChooseAttack(Actor *a);   /* the script, NULL for no attack now */
const u8 *EnemyTwoPartLookUpStruck(Actor *a);   /* the script for when it is struck */

#endif
