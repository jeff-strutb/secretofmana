/* actor_strikes.h: who hits whom among the characters and the actors with programs of their own. */
#ifndef SOM_ACTOR_ACTOR_STRIKES_H
#define SOM_ACTOR_ACTOR_STRIKES_H

#include "system/state.h"

/* actor_strikes.c: looks for a character the actor strikes, and for one who strikes it, and notes the hit in hit_by of
   the one struck and has_hit of the other. */
void EnemyCheckStrikes(Actor *a);
void EnemyCheckStruck(Actor *a);

/* actor_hits.c */
typedef enum HeroTouch {
    TOUCH_NONE,
    TOUCH_NEW,                          /* now noted as a hit by the owner */
    TOUCH_NOTED                         /* the owner's hit on this character was noted before: nothing is done */
} HeroTouch;
HeroTouch ActorOwnerHitsHero(Actor *a); /* the actor's strike box against the characters; the hit is boss.owner's */

/* What has ended a thing an enemy has thrown: its owner when that has fallen, the thing itself when it hit a
   character, NULL while it flies on. (EnemyMarksmanShotFly shows the burst on the one it gets, so on the fallen boss.) */
Actor *ActorMissileIsOver(Actor *a);

int EnemyFindStruckHero(Actor *a);      /* actor_strikes.c: the first character the actor's strike box lands on, -1 for none; notes
                                           nothing */

void ActorMarkHitOnHero(Actor *a);      /* named by the scripts: it hits the character in boss.nearest_hero, wherever he is */

#endif
