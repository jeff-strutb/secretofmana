/* actor_companions.h: small actors made for others: a shadow, a picture carried along, one that plays once. */
#ifndef SOM_ACTOR_ACTOR_COMPANIONS_H
#define SOM_ACTOR_ACTOR_COMPANIONS_H

#include "system/state.h"

/* Gives an actor a shadow and notes its size (1 to 7) in the record. Without a free actor there is none. */
void ActorMakeShadow(Actor *owner, int size);

/* State routines, for ActorMake; true when the actor is over. */

/* Who makes it sets boss.owner and boss.shadow_size. It goes when the owner's shadow_size is 0. */
bool ActorShadowUpdate(Actor *a);

bool ActorFlashUpdate(Actor *a);        /* plays the animation of a blast once at its place */

/* A picture that stays at a distance from boss.owner until its animation is over. Who makes it sets boss.owner,
   boss.animation and the distance. */
typedef struct __attribute__((may_alias)) ActorCarriedOwn { s16 x, y; } ActorCarriedOwn;
_Static_assert(sizeof(ActorCarriedOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline ActorCarriedOwn *carried_own(Actor *a) { return (ActorCarriedOwn *)&a->boss.own; }
bool ActorCarriedUpdate(Actor *a);

bool ActorHelperFarUpdate(Actor *a);    /* sets up the place of the text in the flight (menu/text.h) and stays */

#endif
