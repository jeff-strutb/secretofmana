/* ring_place.h: from an angle and a radius to a place on the screen. */
#ifndef SOM_MENU_RING_PLACE_H
#define SOM_MENU_RING_PLACE_H

#include "system/types.h"

typedef struct RingPoint { s16 x, y; } RingPoint;

/* `angle` from the top, clockwise, RING_FULL_TURN a full turn, taken round it. The radius is 0 to 255. */
RingPoint RingPlaceOnCircle(int angle, int radius, s16 middle_x, s16 middle_y);

#endif
