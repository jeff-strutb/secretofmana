/* actor_colours.h: orders that change an actor's own colours, and the actors that do nothing but move colours. */
#ifndef SOM_ACTOR_ACTOR_COLOURS_H
#define SOM_ACTOR_ACTOR_COLOURS_H

#include "system/state.h"

/* Carries out one of the actor's two orders and clears or changes it: `order` is the field it stands in
   (a->colour_orders.order or second_order), `number` what goes with it. For ActorRunColourOrders. */
void ActorColourOrder(Actor *a, u8 *order, u8 number);

void ActorTurnRowColours(Actor *a);     /* actor_defeat.c: moves the colours of each of its sets round by one place */

/* State routines, for ActorMake. None of these actors ever goes by itself. */
bool EffectGlowUpdate(Actor *a);        /* effect_glow.c: set 14 goes through a row of lists of colours */
bool EffectColourRunUpdate(Actor *a);   /* effect_glow.c: the last four colours of sets 13 and 14 move round */

/* boss_colours.c; named by the setup scripts */
bool EnemyShineUpdate(Actor *a);        /* the last four colours of set 14 move round */
bool EnemyPulseUpdate(Actor *a);        /* a colour goes to and fro between two lists */
bool EnemyPulseOtherUpdate(Actor *a);   /* the same between two others; for both versions (JP: EnemyPulseSecondUpdate) */

#endif
