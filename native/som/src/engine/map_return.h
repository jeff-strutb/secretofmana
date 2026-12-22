/* map_return.h: the way back to a map: where the picture and the objects stood (g.way_back, g.kept_way_back). */
#ifndef SOM_ENGINE_MAP_RETURN_H
#define SOM_ENGINE_MAP_RETURN_H

#include "system/state.h"

void MapNoteReturn(void);                       /* notes how the map stands now; for MapNoteReturnFar too */
void MapNoteReturnAndKeep(void);                /* and a second copy, for a way back later */
void MapRecallReturn(void);                     /* the kept one becomes the map to go to */
void MapScrollAsNoted(void);                    /* both layers stand as noted: the pictures of the map are drawn from there */

#endif
