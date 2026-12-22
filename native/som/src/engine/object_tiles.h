/* object_tiles.h: the tiles of what the six foremost objects hold and of the effects they are under, unpacked. */
#ifndef SOM_OBJECT_TILES_H
#define SOM_OBJECT_TILES_H

#include "system/state.h"

enum { PACKED_TILE = 24, ROOM_TILES = 128, ROOM_SECOND_HALF = 64 };

/* Which of the 15 colours the six of a packed tile become. */
typedef enum TileColours { COLOURS_0_TO_5, COLOURS_6_TO_11, COLOURS_10_TO_15 } TileColours;

/* Unpacks tiles (SET_HELD_TILES, SET_CASTING_TILES, SET_DIGIT_TILES) into the object's room, from tile `first` on; the colours go by
   the object: heroes and enemies 1, 2 and 3 have the three kinds in turn. */
void ObjectTilesUnpack(const Actor *a, int first, const u8 *packed, int count);
/* The same into a buffer of 32 bytes a tile. */
void ObjectTilesUnpackBySet(TileColours colours, const u8 *packed, u8 *to, int count);
/* A tile of the object's room, for a list of tiles to send. */
TileRef ObjectTile(const Actor *a, int tile);

#endif
