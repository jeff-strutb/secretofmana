/* effect_doors.h: effects that the enemies' code starts on an actor. */
#ifndef SOM_EFFECT_DOORS_H
#define SOM_EFFECT_DOORS_H

#include "system/flow.h"
#include "system/state.h"

/* A number over the actor's head, in a row of the numbers' colours; nothing while a great spell or an event holds the party
   (bit 7 of g.hold_marks). */
void EffectShowNumber(Actor *a, u16 number, u8 colours);
/* Has an actor cast its spell at once, without the time of gathering power. It goes on over several frames: call it again
   with the same actor until it is DONE. */
Progress EffectCastSpell(Actor *caster);

#endif
