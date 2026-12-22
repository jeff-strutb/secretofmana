/* light_ring.h: the round of light that spreads from the first hero and shrinks again, with sparks around it. */
#ifndef SOM_ENGINE_LIGHT_RING_H
#define SOM_ENGINE_LIGHT_RING_H

#include "system/flow.h"

/* The whole show, a frame for each of 512 sizes, in which nothing else of the game goes on. */
Progress EffectLightRing(void);

#endif
