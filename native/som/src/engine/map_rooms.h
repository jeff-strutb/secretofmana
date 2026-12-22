/* map_rooms.h: which fields of a map are seen beside the original's screen, and what stands in for the others. For map_view.c. */
#ifndef SOM_ENGINE_MAP_ROOMS_H
#define SOM_ENGINE_MAP_ROOMS_H

#include "system/types.h"

typedef struct MapField { u8 column, row; } MapField;

/* What is shown at a place of the map, which can lie outside it. */
typedef struct FieldSeen {
    MapField shown;                     /* the field whose picture is there */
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

void MapRoomsReach(bool second_plane, int column, int row);     /* a hero stands there */
void MapRoomsSee(int column, int row);                          /* the screen's corner is in this field */

FieldSeen MapRoomsField(int column, int row);

#endif
