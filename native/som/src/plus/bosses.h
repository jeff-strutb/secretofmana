/* bosses.h: "New Game +": what some of the great enemies do besides. */
#ifndef SOM_PLUS_BOSSES_H
#define SOM_PLUS_BOSSES_H

#include "system/state.h"

/* The one that spins, once it is angry: a spout of water around it, and a pull towards it on every hero who is not close by. */
void plus_boss_waterspout(Actor *boss);
void plus_boss_pulls(const Actor *boss);

/* One of the three that catch heroes is beaten: the others get a barrier of ice. */
void plus_boss_avenged(Actor *beaten);

#endif
