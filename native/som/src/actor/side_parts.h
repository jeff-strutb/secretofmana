/* side_parts.h: the two parts at the sides of the boss that leaps on a character (pouncer_boss.c), which makes them. */
#ifndef SOM_ACTOR_SIDE_PARTS_H
#define SOM_ACTOR_SIDE_PARTS_H

#include "system/state.h"

/* What a part keeps for itself. Who makes it sets boss.owner to the boss, and `second`. */
typedef struct __attribute__((may_alias)) SidePartOwn {
    bool second;                /* the second part, which is turned over */
    u16 animation;              /* the animation it was last given */
} SidePartOwn;
_Static_assert(sizeof(SidePartOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline SidePartOwn *side_part_own(Actor *a) { return (SidePartOwn *)&a->boss.own; }

bool EnemySidePartUpdate(Actor *a);             /* a part's state routine, for ActorMake; true when it is to go */
void EnemySideBossLetGo(Actor *a);              /* the boss lets the caught character go; named by the data */

#endif
