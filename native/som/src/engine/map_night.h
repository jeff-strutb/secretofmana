/* map_night.h: the night scene of the prologue beside what the original drew of it. For map_rooms.c. */
#ifndef SOM_ENGINE_MAP_NIGHT_H
#define SOM_ENGINE_MAP_NIGHT_H

#include "engine/map_rooms.h"

/* The field that stands at a place of that scene; false on every other map. */
bool MapNightField(int column, int row, MapField *shown);

#endif
