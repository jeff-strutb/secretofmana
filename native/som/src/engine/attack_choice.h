/* attack_choice.h: whom an actor attacks, and with which of his attacks. */
#ifndef SOM_ATTACK_CHOICE_H
#define SOM_ATTACK_CHOICE_H

#include "system/state.h"

/* The animation with which he attacks. It goes by his weapon's charge, how far off the target is, what ails the target
   and the lowest bit of the frame counter. Without target_known the target is looked for first; a->target is set in any
   case. */
u8 ObjectChooseAttack(Actor *a, bool target_known);

#endif
