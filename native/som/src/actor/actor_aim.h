/* actor_aim.h: how a big enemy finds the characters, and how it is itself (actor_aim.c, actor_measure.c).
   A character is meant by his number, 0 to 2. */
#ifndef SOM_ACTOR_AIM_H
#define SOM_ACTOR_AIM_H

#include "data/tables.h"
#include "system/state.h"

/* The distance is always that across plus that down. Those not in play or fallen are left out; with nobody left it is 0. */
int ActorFindNearestHero(const Actor *a);       /* of two as near the first */
int ActorFindFarthestHero(const Actor *a);      /* of two as far the last */

/* The nearest and his direction, into boss.nearest_hero and boss.hero_direction. */
void ActorLookAtNearestEight(Actor *a);
void ActorLookAtNearestFour(Actor *a);

/* Directions as in actor_math.h. */
int ActorHeroDirection4(const Actor *a, int hero);
int ActorHeroDirection8(const Actor *a, int hero);
int ActorHeroDirection256(const Actor *a, int hero);

int ActorDistanceToHero(const Actor *a, int hero);      /* in dots */
int ActorDistanceSteps(const Actor *a, int hero);       /* in whole steps of 16 dots */
int ActorNearnessOfHero(const Actor *a, int hero);      /* 0 near, below 32 dots, to 4 far */
bool ActorIsOffHeroLines(const Actor *a, int hero);     /* 16 dots or more to a side of him, and 8 above or below */

/* The speed. `steering` has two numbers for each of 8 directions: what is added across and down for boss.hero_direction.
   Whole dots; neither speed goes past `limit`, either way. */
void ActorSpeedUpTowards(Actor *a, int limit, const s16le *steering);
void ActorSpeedStraightAtHero(Actor *a, int speed);     /* at boss.nearest_hero; whole dots a frame each way */

void ActorSetAttackWait(Actor *a);      /* boss.pause: half of 100 less its agility */

/* How it is itself. */
int ActorOwnLoss(const Actor *a);       /* how often what it has left goes into its full hit points, 4 at most: 1 while it has
                                           more than half. 0 if it has fallen */
bool ActorWasStruck(Actor *a);          /* since this was last asked; always once it has fallen */
bool ActorTakeSecondMark(Actor *a);     /* boss.second_mark was set; it is cleared */

#endif
