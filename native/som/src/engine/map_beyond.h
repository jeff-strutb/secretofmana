/* map_beyond.h: how a map goes on past its edges, where the original has nothing. For map_rooms.c. */
#ifndef SOM_ENGINE_MAP_BEYOND_H
#define SOM_ENGINE_MAP_BEYOND_H

#include "system/state.h"

enum { BEYOND = 40 };                                   /* fields looked at on each side of the map */
enum { BEYOND_WIDEST = MAP_FIELDS + 2 * BEYOND };
enum { MOST_KINDS = 1200 };                             /* fields of one map that look different; those over it count as the last one */
enum { SIDE_DOTS = 16 };

typedef enum Side { LEFT_SIDE, RIGHT_SIDE, UPPER_SIDE, LOWER_SIDE, SIDES } Side;

/* The dots along the four sides of a field, as they are seen: 15 bits of colour each. */
typedef struct KindSides { u16 dots[SIDES][SIDE_DOTS]; } KindSides;

enum { NO_KIND = 0xFFFF };

/* A map of numbers of kinds. The map itself is given, with its first field at [BEYOND][BEYOND]; every place in it and round it that is NO_KIND
   is made. `nothing` is the kind that lies between closed rooms, or NO_KIND. */
typedef struct BeyondMap {
    u16 kinds, width, height, nothing;
    u16 at[BEYOND_WIDEST][BEYOND_WIDEST];               /* [row][column] */
} BeyondMap;

void MapBeyondMake(BeyondMap *map, const KindSides sides[]);

#endif
