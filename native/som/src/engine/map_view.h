/* map_view.h: the map in a view larger than the original's screen. docs/som/native/VIEW.md has the rules. */
#ifndef SOM_ENGINE_MAP_VIEW_H
#define SOM_ENGINE_MAP_VIEW_H

#include "engine/map_parts.h"

/* ---- what the drawing of the map tells: these fields now look as they are laid ---- */
void MapViewRowDrawn(const MapLayer *layer, int row);
void MapViewFieldDrawn(const MapLayer *layer, int row, int column);
void MapViewAllDrawn(void);
void MapViewLaid(void);                 /* the map's fields were laid anew: its edges and rooms are to be worked out again */
void MapViewForget(void);               /* it is another map */
void MapViewTurned(void);               /* it is seen from another place (engine/views.h) */

void MapViewEmptied(void);              /* video_init() has emptied the two wide maps */

/* ---- the end of a frame ---- */
void MapViewFollow(void);               /* the scrolls just set belong to where the layers stand now */
void MapViewUpdate(void);               /* at the end of every update: brings picture.wide and its maps up to date */

/* ---- for the objects ---- */
/* The place on a layer of the map that is at the screen's left or upper edge, which can lie before the first field. False: the map comes round there, or
   the view is not larger, and the scroll alone tells it. */
bool MapViewEdgeAcross(bool second_plane, int *at);
bool MapViewEdgeDown(bool second_plane, int *at);
/* Whether a place on the screen lies beside the original's one, on a field that is not shown as itself. */
bool MapViewHidesPlace(bool second_plane, int x, int y);
/* Whether a field belongs to a room that is not shown from here. Never in a view of the original's size. */
bool MapViewHidesField(bool second_plane, int column, int row);

#endif
