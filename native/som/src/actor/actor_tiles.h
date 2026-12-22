/*
 * actor_tiles.h: the tiles of the big enemies (actor_tiles.c, picture_unpack.c).
 *
 * g.actor_sheet holds them, two by two in blocks, 8 blocks to a row. The sprites' tiles have room for 77 blocks: the
 * slots, whose first tiles data.tile_slot_tiles gives. A picture asks for its blocks at each turn, and one that has no
 * slot yet gets one and is sent there at once. The original could send only a few a frame and left the rest for the next.
 */
#ifndef SOM_ACTOR_TILES_H
#define SOM_ACTOR_TILES_H

#include "system/state.h"

/* Gives the slots free again, as g.tile_slot_start_table has them; each time g.frame_turn is 0. */
void ActorSlotsStart(void);
/* When a map starts: until the next ActorSlotsStart every slot holds block 0 and no other can have one. For
   ActorClearMemory and command 24 of the setup scripts (SETUP_CLEAR_RECORDS). */
void ActorSlotsForget(void);

/* A slot for every block of a->boss.picture, in the slots from the first on or, without LOOK_FIRST_SLOTS, from 48 on. */
void ActorAskTiles(Actor *a);
/* The same for the block one tile of the sheet belongs to, 0 to 511, in the slots from the first on. False: none is free. */
bool ActorAskBlockFirst(int tile);
/* Where a tile of the sheet is among the sprites' tiles now. */
int ActorTileShown(int tile);
/* Sends the block a slot holds to its place among the sprites' tiles. For SpriteStoreSendAgain, which does it for all slots
   that hold one, after another screen has used that place. */
void ActorSendSlot(int slot);

/* Copies the tiles of one of data.actor_tile_loads to where they belong: the sheet, or a tile set of the screen, the dots of the
   turning layer among them. The converter has unpacked them; this stands for ActorUnpackToRam, ToVram, TurnPicture,
   TwiceToVram and TwiceTurnPicture. The flyer's two pictures go to the screen in parts during the fight: for those
   actor_vblank.h has a call of its own, as what was sent last counts for ActorBlankTransfers. */
void ActorTilesLoad(int number);
/* The tiles a spell's or a weapon's effect needs, up to four pieces, into the sheet's last quarter. */
void EffectUnpackPieces(int effect);

#endif
