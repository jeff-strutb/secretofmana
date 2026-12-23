/* world.h: the world of a "New Game +" seen from the air. Its map changes with the story, and has waves, more kinds of forest and dunes.
   All that is in the pictures that are not ours (plus/art.h); without them the world is the usual one. */
#ifndef SOM_PLUS_WORLD_H
#define SOM_PLUS_WORLD_H

#include "engine/flight_map.h"
#include "plus/plus.h"

bool plus_world(void);                          /* the world is that of a "New Game +" */

/* The map has more kinds of field than the 192 of the usual one: which of those a kind is like, for a landing and for a small map. */
u8 plus_usual_field(u8 kind);

/* A row of the world as the story has made it: `fields`, or `room` with what is different. */
const u8 *plus_world_row(int row, const u8 *fields, u8 room[WORLD_FIELDS]);

/* The great tree stands upright from whichever side it is seen: it has five looks, of which one lies on the map. */
enum { TREE_FIRST_ROW = 0x2E, TREE_FIRST_COLUMN = 0x4C, TREE_FIELDS = 5 };
int plus_tree_look(void);                       /* 0 from above, 1 to 4 on a flight north, east, south and west; -1: it is not to be seen */

const u8 *plus_moving_ground(const u8 *usual);  /* the 64 pictures of the ground's tiles that move */
void plus_move_ground(void);                    /* those the usual world has not, behind the usual ones of a frame of the flight */

#endif
