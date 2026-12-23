/* feedback.h: "New Game +": an enemy that a hero's blow harms trembles with a sound at once, and is like a ghost once it has to fall. */
#ifndef SOM_PLUS_FEEDBACK_H
#define SOM_PLUS_FEEDBACK_H

#include "system/state.h"

void plus_blow_felt(Actor *struck, const Actor *attacker);      /* the damage is in struck->damage */
bool plus_was_ghost(Actor *who);                                /* it was one, whose sound has been heard; it is none any more */
bool plus_no_shadow(const Actor *who);

#endif
