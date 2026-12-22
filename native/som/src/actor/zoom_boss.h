/* zoom_boss.h: the boss on the turning layer whose size goes with its hit points, and the actor that draws it
   (zoom_boss.c, zoom_follower.c, enemy_zoom.c). */
#ifndef SOM_ZOOM_BOSS_H
#define SOM_ZOOM_BOSS_H

#include "system/state.h"

typedef struct __attribute__((may_alias)) ZoomBossOwn {
    Actor *follower;            /* the actor that draws it, NULL when none was free */
    u8 nature;                  /* first form: 0 to 3, picks its elements, its colours and what it sends out */
    bool sent_out;              /* first form: it has sent something out since it last took on a nature */
    bool struck;                /* it was struck a moment ago: the picture throbs faster */
} ZoomBossOwn;
_Static_assert(sizeof(ZoomBossOwn) <= sizeof(((Boss *)0)->own), "ZoomBossOwn does not fit");
static inline ZoomBossOwn *zoom_boss_own(Actor *a) { return (ZoomBossOwn *)&a->boss.own; }

/* The follower. Its boss is boss.owner; the size is as in flyer.h. */
typedef struct __attribute__((may_alias)) ZoomFollowerOwn {
    u16 throb;                  /* angle of the wave that is added to the size, 1024 to a turn */
    u16 size;                   /* goes by one a frame to size_goal */
    u16 size_goal;              /* set by the boss */
} ZoomFollowerOwn;
_Static_assert(sizeof(ZoomFollowerOwn) <= sizeof(((Boss *)0)->own), "ZoomFollowerOwn does not fit");
static inline ZoomFollowerOwn *zoom_follower_own(Actor *a) { return (ZoomFollowerOwn *)&a->boss.own; }

bool EnemyZoomBossUpdate(Actor *a);     /* state routine of the boss; true when it is done */
bool EnemyZoomFollowerUpdate(Actor *a); /* state routine of the actor that draws it; true when it may go */

/* between the three files */
void EnemyZoomStep(Actor *follower);    /* the size one step nearer to its goal, the way this form goes */

#endif
