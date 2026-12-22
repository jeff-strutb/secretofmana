/* wall_enemy.h: the wall that comes down on the characters (wall_enemy.c), its two eyes (wall_eyes.c), their pupils
 * (wall_pupils.c) and the two pictures that go with them (wall_lids.c). */
#ifndef SOM_ACTOR_WALL_ENEMY_H
#define SOM_ACTOR_WALL_ENEMY_H

#include "system/state.h"

/* The states of the wall. From WALL_ENDS on they are those of the common end of all bosses. */
enum { WALL_STARTS, WALL_WAITS, WALL_WATCHES, WALL_ACTS, WALL_ENDS, WALL_SPARKS, WALL_GONE };

/* Whose turn it is. The three are the first three enemies of the map, in this order. */
typedef enum WallTurn { TURN_WALL, TURN_LEFT_EYE, TURN_RIGHT_EYE, WALL_TURNS } WallTurn;

/* What the wall keeps for itself. */
typedef struct __attribute__((may_alias)) WallOwn {
    u16 blind_turns;            /* turns of its own since both eyes are down; at the third the first form falls */
    u8 turn;                    /* WallTurn */
    u8 order_for;               /* TURN_LEFT_EYE or TURN_RIGHT_EYE while an eye is to act, TURN_WALL for no order */
    u8 act;                     /* which of its acts: 0 to 2 for the left eye, 0 or 1 for the right */
    bool pulls_right;           /* the side the dragging spell pulls to; changes over with each attack on the farthest character */
} WallOwn;
_Static_assert(sizeof(WallOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline WallOwn *wall_own(Actor *a) { return (WallOwn *)&a->boss.own; }

/* What a pupil or a lid keeps for itself; boss.owner is its eye. An eye's boss.owner is the wall. */
typedef struct __attribute__((may_alias)) WallPartOwn {
    Actor *wall;
    u8 act;                     /* pupil: the act it was ordered to do */
} WallPartOwn;
_Static_assert(sizeof(WallPartOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline WallPartOwn *wall_part_own(Actor *a) { return (WallPartOwn *)&a->boss.own; }

/* State routines; true when the actor is to go. */
bool EnemyWallUpdate(Actor *a);                 /* the wall; named by the data */
bool EnemyWallLeftEyeUpdate(Actor *a);
bool EnemyWallRightEyeUpdate(Actor *a);
bool EnemyWallLeftPupilUpdate(Actor *a);
bool EnemyWallRightPupilUpdate(Actor *a);
bool EnemyWallLeftLidUpdate(Actor *a);
bool EnemyWallRightLidUpdate(Actor *a);

#endif
