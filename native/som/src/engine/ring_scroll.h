/* ring_scroll.h: the ring menu over the map, which is scrolled down first where the heroes have too little room above. */
#ifndef SOM_ENGINE_RING_SCROLL_H
#define SOM_ENGINE_RING_SCROLL_H

#include "system/flow.h"
#include "system/state.h"

/* Opens `owner`'s ring for the player of `asker`, his own hero or the one he leads, and goes back to the map after it. DONE at once if the
   asker is busy. The asker becomes the led hero, and the room is made above him. Each frame of the scrolling is a whole one of the map. */
Progress MenuOpenRingOverMap(Actor *asker, Actor *owner);

/* Behind the logo: moves the picture 1024 dots to the left, on to the next part of the opening scene, in 128 frames.
   DONE at once unless g.door_number is that scene's. */
Progress MapScrollAtOpening(void);

#endif
