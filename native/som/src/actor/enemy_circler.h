/* enemy_circler.h: a thing that circles round a boss. Who makes it (orbit_enemy.c) fills its view in. */
#ifndef SOM_ACTOR_ENEMY_CIRCLER_H
#define SOM_ACTOR_ENEMY_CIRCLER_H

#include "system/state.h"

/* What a circling thing keeps for itself. The angles have 1024 steps a turn. */
typedef struct __attribute__((may_alias)) EnemyCirclerOwn {
    Actor *boss;                /* whom it circles round */
    u16 angle_across;           /* its sine gives the place across */
    u16 angle_down;             /* its cosine gives the place down */
    s16 radius;
    s16 middle_x, middle_y;     /* middle of its circle, seen from the boss */
} EnemyCirclerOwn;
_Static_assert(sizeof(EnemyCirclerOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline EnemyCirclerOwn *circler_own(Actor *a) { return (EnemyCirclerOwn *)&a->boss.own; }

void EnemyCirclerTurn(Actor *a);        /* turns both angles on by one frame */
void EnemyCirclerPlace(Actor *a);       /* puts it where its angles, its radius and the boss's place say */

#endif
