/* map_rooms.h: which fields of a map are seen beside the original's screen, and what stands in for the others. For map_view.c. */
#ifndef SOM_ENGINE_MAP_ROOMS_H
#define SOM_ENGINE_MAP_ROOMS_H

#include "system/state.h"

typedef struct MapField { u8 column, row; } MapField;

/* What is shown at a place of the map, which can lie outside it. */
typedef struct FieldSeen {
    MapField shown[LAYERS];             /* the field whose picture is there, for each layer */
    bool is_itself;                     /* that is the field of this place */
    bool is_covered;                    /* another room is there, which is not to be seen from this one */
} FieldSeen;

void MapRoomsForget(void);              /* the map is another one */
void MapRoomsLookAgain(void);           /* it is the same, but some of its fields have changed */
void MapRoomsFind(void);                /* works all out, if that is still to be done */

/* The map is a loop: the heroes can walk over this edge and come in at the other. */
bool MapRoomsLoopAcross(void);
bool MapRoomsLoopDown(void);
/* The layer the heroes walk on, by whose fields all here is counted; and whether a layer is that one or goes with it. */
int MapRoomsHome(void);
bool MapRoomsHold(int layer);
/* How much of a layer is drawn, in fields: some are far larger than their picture, and empty beside and below it. */
MapField MapRoomsDrawn(int layer);
/* A layer's picture has no end: its first row goes on where its last one ends. A sky over a wood does not. */
bool MapRoomsJoinsDown(int layer);

/* A layer whose picture ends in rows of one single tile, as a sky does: the first of them, or 0. */
int MapRoomsPlainFrom(int layer);

/* What stands in the layer's first row at this column can go on upwards: the rows below it show the same, as with a pillar. */
bool MapRoomsGoesUp(int layer, int column);

void MapRoomsReach(bool second_plane, int column, int row);     /* a hero stands there */
void MapRoomsSee(int column, int row);                          /* the screen's corner is in this field */

FieldSeen MapRoomsField(int column, int row);

#endif
