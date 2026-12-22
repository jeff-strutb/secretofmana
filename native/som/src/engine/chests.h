/* chests.h: chests that beaten enemies leave. */
#ifndef SOM_CHESTS_H
#define SOM_CHESTS_H

#include "system/state.h"

void StatusChestOpen(Actor *opener, Actor *chest);      /* it gives what it holds, or a message names its trap */
/* The end of the opening: its trap or its orb works on who opened it, the hero with MARK_AT_CHEST. `opener` is taken when there is none
   any more; NULL for nobody: then an orb still shows, a trap still draws its random number, and no hero is touched. */
void StatusChestSpring(Actor *opener, Actor *chest);

#endif
