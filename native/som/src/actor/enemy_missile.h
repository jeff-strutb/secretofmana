/* enemy_missile.h: a thing a boss sends out: it opens, flies up, comes down on a character and bursts. */
#ifndef SOM_ACTOR_ENEMY_MISSILE_H
#define SOM_ACTOR_ENEMY_MISSILE_H

#include "system/state.h"

/* What the missile keeps for itself. Who makes it sets `target`, and boss.owner to the one who sent it. */
typedef struct __attribute__((may_alias)) EnemyMissileOwn {
    Actor *target;              /* the character it comes down on */
    bool was_rising;            /* in the frame before it still went up */
    bool has_touched;           /* the burst has touched a character and does not do so again */
} EnemyMissileOwn;
_Static_assert(sizeof(EnemyMissileOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline EnemyMissileOwn *missile_own(Actor *a) { return (EnemyMissileOwn *)&a->boss.own; }

bool EnemyMissileUpdate(Actor *a);      /* its state routine, for ActorMake; true when it is over */

#endif
