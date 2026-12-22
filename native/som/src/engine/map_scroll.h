/* map_scroll.h: scrolling the two layers of a map. */
#ifndef SOM_ENGINE_MAP_SCROLL_H
#define SOM_ENGINE_MAP_SCROLL_H

#include "system/types.h"

/* Scrolls by g.scroll_step_x and g.scroll_step_y after a hero's step: the layer he walks on goes along exactly, the other
   follows in its own way. Nothing while the map is being left, or while g.door_number is 0. The steps are then the
   other layer's. */
void MapScrollAfterHero(bool on_second_layer);

/* The same led by the first layer, whatever goes on. */
void MapScrollFirstLeads(void);

/* A frame's motion of the layers that move by themselves: water, clouds. */
void MapScrollByItself(void);

/* Draws the rows and columns of fields that scrolling has brought to the edges, and the row of a field that was changed
   (g.changed_field_layer). Once a frame, after all scrolling. */
void MapScrollFindEdges(void);

#endif
