/* flight_map.h: the map of the world, and the part of it that lies under a flight. */
#ifndef SOM_ENGINE_FLIGHT_MAP_H
#define SOM_ENGINE_FLIGHT_MAP_H

#include "system/types.h"

/* The world is 512 fields square, 8 dots a field; the ground's picture shows 128 by 128 of them. */
enum { WORLD_FIELDS = 512, GROUND_FIELDS = 128 };

/* One row of the world, 512 fields; the row comes round. `room` is for one that the story has changed. */
const u8 *WorldRow(int row, u8 room[WORLD_FIELDS]);

/* Fills the ground's picture and the horizon's layers round the place of the flight, at its start. */
void FlightMapFillPicture(void);

/* Puts the row and the column that g.flight_row_wanted and g.flight_column_wanted name into the ground's picture. */
void FlightMapFetch(void);

/* The field of the ground at a place in the world in dots, as the flight has fetched it: for a landing. */
u8 FlightFieldAt(u16 x, u16 y);

#endif
