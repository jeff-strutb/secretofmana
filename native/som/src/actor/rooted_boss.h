/* rooted_boss.h: the boss that comes out of the ground in changing places, its two arms and the ball it throws. */
#ifndef SOM_ACTOR_ROOTED_BOSS_H
#define SOM_ACTOR_ROOTED_BOSS_H

#include "system/state.h"

/* The states of the boss. From ROOTED_ENDS on they are those of the common end of all bosses. */
enum {
    ROOTED_STARTS, ROOTED_COMES_UP, ROOTED_WAITS, ROOTED_GROWS_ARMS, ROOTED_OPENS, ROOTED_HEAD_FALLS, ROOTED_THROWS,
    ROOTED_HEAD_SINKS, ROOTED_GOES_DOWN, ROOTED_CASTS, ROOTED_HEAD_KNOCKED, ROOTED_UNDER_GROUND, ROOTED_RESTS,
    ROOTED_HAS_THROWN, ROOTED_ENDS, ROOTED_SPARKS, ROOTED_VANISHES
};

/* What the boss keeps for itself. Its head is the fifth sprite of its picture, the top, and the fourth, below it. */
typedef struct __attribute__((may_alias)) RootedOwn {
    u16 arms_made;              /* how many arms it has made; the first variant makes no more than two */
    u16 swing;                  /* angle of the head's swing while it casts, 1024 steps a turn */
    s16 top_y, low_y;           /* heights of the two while they fall or fly up, in 256ths of a dot */
    s16 top_speed, low_speed;   /* their speeds down, in 256ths of a dot */
    s8 top_x, low_x;            /* where the two were across before the swing */
    bool arms_seen_to;          /* since it came up it has looked after its arms */
    bool arms_over;             /* the first variant has used up its arms: it does not wait for its ball any more */
    bool was_knocked;           /* its head was knocked up since it came out: after a throw it waits for the ball */
    bool ball_burst;            /* the ball it has thrown is over; set by the ball */
} RootedOwn;
_Static_assert(sizeof(RootedOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline RootedOwn *rooted_own(Actor *a) { return (RootedOwn *)&a->boss.own; }

/* What an arm keeps for itself; boss.owner is the boss. Its last sprite is piece[length]. */
typedef struct __attribute__((may_alias)) RootedArmOwn {
    s16 end_x, end_y;           /* where the last piece begins, from the arm's place */
    u8 length;                  /* pieces grown so far, 0 to 12 */
    u8 direction;               /* the way the tip points, 0 to 7 */
    bool goes_under;            /* it was hurt: once it has shrunk it goes into the ground */
} RootedArmOwn;
_Static_assert(sizeof(RootedArmOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline RootedArmOwn *rooted_arm_own(Actor *a) { return (RootedArmOwn *)&a->boss.own; }

/* What the ball keeps for itself; boss.owner is the boss, boss.nearest_hero whom it is thrown at. */
typedef struct __attribute__((may_alias)) RootedBallOwn {
    bool has_hit;               /* its burst has hit a character */
} RootedBallOwn;
_Static_assert(sizeof(RootedBallOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline RootedBallOwn *rooted_ball_own(Actor *a) { return (RootedBallOwn *)&a->boss.own; }

/* State routines; true when the actor is to go. */
bool EnemyRootedUpdate(Actor *a);       /* the boss; named by the data */
bool EnemyArmUpdate(Actor *a);          /* rooted_arms.c: an arm */
bool EnemyBallUpdate(Actor *a);         /* rooted_ball.c: the ball */

#endif
