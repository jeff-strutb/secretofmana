/* object_tile_sending.h: the pictures of the objects, on their way to TILES_SPRITES. */
#ifndef SOM_OBJECT_TILE_SENDING_H
#define SOM_OBJECT_TILE_SENDING_H

#include "system/state.h"

/* The new pictures of those whose turn it is, by g.frame_turn: 0 to 2 the enemies, 3 the bodies of the heroes and what the
   first holds, 4 what the other two hold. The tiles are those listed in a->body_tiles and a->held_tiles: four a piece, the
   upper two and then the lower two; NULL sends an empty tile. While a boss is in play its own turn, ActorBlankTransfers(),
   takes the place of the enemies' bodies. */
void ScreenSendObjectTiles(void);

#endif
