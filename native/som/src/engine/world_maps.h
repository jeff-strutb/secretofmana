/* world_maps.h: the map of the world, as a globe and flat, and the marks on it. */
#ifndef SOM_ENGINE_WORLD_MAPS_H
#define SOM_ENGINE_WORLD_MAPS_H

#include "system/flow.h"

typedef enum WorldMap { NO_WORLD_MAP, WORLD_MAP_GLOBE, WORLD_MAP_FLAT } WorldMap;
/* The world as a globe or flat, first the one named here, then the other when the player asks for it, until he leaves it with B. It has
   taken the whole screen: a flight sets everything up again after it. */
Progress MapGlobeShow(WorldMap first);
WorldMap WorldMapShown(void);

/* ---- between the two maps ---- */
typedef enum WorldMapEnd { WORLD_MAP_GOES_ON, WORLD_MAP_LEFT, WORLD_MAP_OTHER } WorldMapEnd;   /* other: the other map */

/* Each begins with ...SetUp and then has one ...Frame a frame. */
void GlobeSetUp(void);
WorldMapEnd GlobeFrame(void);
void FlatMapSetUp(void);
WorldMapEnd FlatMapFrame(void);

/* The marks' tiles, colour and sprites, all hidden. */
void MapWorldMarksSetUp(void);
/* The frame in the middle of the screen, blinking by the count of frames. */
void MapWorldFrameMiddle(u16 frames);
/* The frame at a field of the world, 0 to 511 each way, and the goal, on the flat map scrolled down by `scroll` lines. */
void MapWorldMarksShow(u16 frames, int x, int y, int scroll);

#endif
