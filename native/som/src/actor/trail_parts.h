/* trail_parts.h: the parts that trail behind a boss one after the other, each on the path of the one before it. */
#ifndef SOM_ACTOR_TRAIL_PARTS_H
#define SOM_ACTOR_TRAIL_PARTS_H

#include "system/state.h"

/* What a part keeps for itself. Who makes it sets boss.owner (the part before it, or the boss), `angle` and `width`,
   and for the second kind boss.variant, its form. */
typedef struct __attribute__((may_alias)) EnemyTrailOwn {
    struct { s16 x, y; } path[5];       /* where the owner was, the oldest first */
    u16 angle;                          /* of its bobbing, 1024 steps a turn */
    u8 width;                           /* of its bobbing */
    bool signal[3];                     /* the bulge that runs down the row, on its way through this part, the newest
                                           first; the first part takes it from holder_own(boss)->signal */
} EnemyTrailOwn;
_Static_assert(sizeof(EnemyTrailOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline EnemyTrailOwn *trail_own(Actor *a) { return (EnemyTrailOwn *)&a->boss.own; }

/* state routines, for ActorMake; true when the part may go */
bool EnemyTrailUpdate(Actor *a);        /* a part with one picture */
bool EnemyTrailTurningUpdate(Actor *a); /* one with pictures for up and down */

#endif
