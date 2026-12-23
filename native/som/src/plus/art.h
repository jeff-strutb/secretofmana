/* art.h: the pictures of the "New Game +" that are not ours. They are there when game.dat was made with the player's copy of the hack they
   come from (tools/convert/art.c), and lie behind the two versions of the data as packs, each with the name of its feature. */
#ifndef SOM_PLUS_ART_H
#define SOM_PLUS_ART_H

#include "data/data.h"
#include "system/state.h"

/* Bytes that belong at a place of a part of the data; they follow, filled up to a multiple of four. */
typedef struct ArtRun { u32le part, bytes, at; } ArtRun;
/* The run of the packs of this name behind another one, NULL for the first; NULL: there is none. */
const ArtRun *plus_next_run(const char *name, const ArtRun *before);

void plus_put_art(void);                    /* into the copies of the data, before all else that is changed there: plus/plus_data.c alone */

/* Some of the better weapons look different from their kind. A second look has tiles, and with a whip frames, of its own. */
bool plus_second_look(const Actor *a);
int plus_look_tile(const Actor *a, int tile);               /* the first of its 64 tiles in SET_HELD_TILES; `tile`: that of its kind */
const u16le *plus_look_frames(const Actor *a, const u16le *frames);     /* its list of frames; `frames`: that of its kind */

/* A boomerang is not in the hand of who has thrown it. */
bool plus_threw_it(const Actor *a);

/* the 64 tiles that move under a flight, in whose place the ground has other ones (plus/world.h) */
const u8 *plus_art_moving_ground(void);

/* Colour `number` of data.ring_icon_colors as it is in a "New Game +", for a saved one of which no copy of the data is made. */
u16 plus_icon_colour(int number);

#endif
