/* world.h: the world of a "New Game +" seen from the air. Its map changes with the story, and has waves, more kinds of forest and dunes: the
   converter has made it of the usual one (tools/convert/art.c). */
#ifndef SOM_PLUS_WORLD_H
#define SOM_PLUS_WORLD_H

#include "engine/flight_map.h"
#include "plus/plus.h"

bool plus_world(void);                          /* the world is that of a "New Game +" */

/* A row of the world as the story has made it: `fields`, or `room` with what is different. */
const u8 *plus_world_row(int row, const u8 *fields, u8 room[WORLD_FIELDS]);

const u8 *plus_moving_ground(const u8 *usual);  /* the 64 pictures of the ground's tiles that move */
void plus_move_ground(void);                    /* those the usual world has not, behind the usual ones of a frame of the flight */

#endif
