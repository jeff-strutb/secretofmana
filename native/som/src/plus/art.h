/* art.h: the pictures of the "New Game +". The converter has made them of the game's own (tools/convert/art.c); in game.dat they lie behind
   the two versions of the data as packs, each with a name, most of them that of their feature. */
#ifndef SOM_PLUS_ART_H
#define SOM_PLUS_ART_H

#include "data/data.h"
#include "system/state.h"

/* Bytes that belong at a place of a part of the data; they follow, filled up to a multiple of four. */
typedef struct ArtRun { u32le part, bytes, at; } ArtRun;
/* The run of the packs of this name behind another one, NULL for the first; NULL: there is none. */
const ArtRun *plus_next_run(const char *name, const ArtRun *before);

void plus_put_art(void);                    /* into the copies of the data, before all else that is changed there: plus/plus_data.c alone */

/* Some of the better weapons look different from their kind: they have tiles of their own. */
bool plus_second_look(const Actor *a);
int plus_look_tile(const Actor *a, int tile);               /* the first of its 64 tiles in SET_HELD_TILES; `tile`: that of its kind */
/* The five colours of what a hero holds, those of its icon; NULL: they are as usual, or magic is on it. */
const u16le *plus_weapon_colours(const Actor *a);

/* A boomerang is not in the hand of who has thrown it. */
bool plus_threw_it(const Actor *a);

/* the 64 tiles that move under a flight, in whose place the ground has other ones (plus/world.h) */
const u8 *plus_art_moving_ground(void);

/* What is light, middle and dark among the colours of an icon, by its set in data.ring_icon_colors. */
const u16le *plus_shades(int set);

/* The world has more kinds of field than the 192 of the usual one: which of those a kind is like. */
u8 plus_kind_of_field(u8 kind);

#endif
