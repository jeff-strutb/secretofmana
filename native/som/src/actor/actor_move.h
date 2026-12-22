/* actor_move.h: moving a big enemy, and what stands in its way (actor_motion.c, actor_push.c, actor_walls.c). */
#ifndef SOM_ACTOR_MOVE_H
#define SOM_ACTOR_MOVE_H

#include "system/state.h"

/* Movements for boss.move_routine or a call: across, then down, by boss.speed_x and speed_y. A step into a wall or a
   character is taken back, and the actor slips two dots along what bars it. */
void ActorMoveWhole(Actor *a);          /* whole dots; the fractions of place and speed are left out and stay */
void ActorMoveFine(Actor *a);           /* the fractions too */
void ActorMoveFree(Actor *a);           /* whole dots, through everything; what it touches is still noted */
void ActorMoveChoosing(Actor *a, bool slides);      /* as ActorMoveWhole, or without the slipping */

/* Questions about the place it is at. What it touches is noted in boss.touches, the side in boss.barred_side. */
bool ActorTouchesWall(Actor *a);        /* outside the map, or with LOOK_MEETS_WALLS one of its edges in a wall */
bool ActorTouchesHero(Actor *a);        /* only for one that is solid and less than 64 dots high; the first character met */
bool ActorMeetsHero(Actor *a, int hero);        /* its body, boss.body_size at its feet, and that character's overlap */

/* The slipping, away from boss.barred_side; it stays where it is when it is barred there too. */
void ActorSlideDown(Actor *a);          /* two dots down, or up when the last side was below */
void ActorSlideAcross(Actor *a);        /* two dots right, or left when it was on the right */

#endif
