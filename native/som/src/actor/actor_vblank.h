/* actor_vblank.h: what the big enemies show besides sprites: a layer of the map, or the turned one. */
#ifndef SOM_ACTOR_VBLANK_H
#define SOM_ACTOR_VBLANK_H

#include "system/state.h"

/* A boss's turn at the end of a frame (ScreenSendObjectTiles): draws one of the actors' random numbers. The highest number
   asked for comes from what the calls below have shown since the last turn. It does not change which byte is drawn, but
   the product it makes is one of walk_on_marks (sprite/script_run.h). So these pictures go through here, not to video.h. */
void ActorBlankTransfers(void);

/* Shows g.actor_layer_map on the second layer, once the map and the layer's place are made: rows that lie above or below the
   picture are empty. Nothing when the layer is far out to a side. */
void ScreenSendLayerMap(void);
/* The turning layer: g.turn, and the first 32 of each row of g.actor_turn_map. Call it in each frame it turns, when g.turn is set. */
void ScreenSendTurnLayer(void);

/* A map's big enemies are set up: nothing of what was shown before counts for the next turn. */
void ActorBlankForget(void);

/* `count` tiles of the turning layer, 64 dots each, to TILES_GROUND from tile `first` on: a picture that comes in by parts. */
void ActorSendTurnTiles(int first, const u8 *dots, int count);
void ActorSendBurst(const u8 *tiles);   /* the 64 tiles of a burst, to TILES_SPRITES from tile 32 on */

#endif
