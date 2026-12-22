/* object_ground.h: the map's ground under objects and missiles, and the part of the map where waiting objects appear. */
#ifndef SOM_ENGINE_OBJECT_GROUND_H
#define SOM_ENGINE_OBJECT_GROUND_H

#include "system/state.h"

/* Tile, priority and level of the place an object has been put on. */
void ObjectLookUpGround(Actor *a);

/* An area of the map in tiles, once for each layer, as they have their own scroll. */
typedef struct AreaPart {
    u8 first_x, first_y;                /* its corner on the first layer */
    u8 second_x, second_y;              /* and on the second */
    u8 width, height;
} AreaPart;
typedef struct MapArea {
    bool whole_map;                     /* the rest does not count */
    AreaPart screen;                    /* as it is for the original's screen: for places that a larger view does not show */
    AreaPart view;                      /* and for the view: for all others */
} MapArea;
MapArea ObjectAreaAhead(void);          /* the strip outside the picture on the side the party walks to */
MapArea ObjectAreaAtStart(void);        /* what has to be there from the start: all of a map with few objects */

/* The height of the ground is added to that of a new missile. */
void ObjectShotAddGround(Missile *m);
/* How high the ground under a flying missile is, 0 to 48; for the kinds that come back always 0. -1: it was a led hero's and
   has set off the event of the tile it is over; it is gone. */
int ObjectShotOverGround(Actor *owner, Missile *m);

#endif
