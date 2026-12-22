/*
 * transfer_queue.h: the picture while a spell effect runs (EffectRun). The list of transfers is gone: tiles, colours and
 * sprites are given to video.h at once. "Until the next vertical blank" is one frame: return WAITING once.
 */
#ifndef SOM_TRANSFER_QUEUE_H
#define SOM_TRANSFER_QUEUE_H

#include "data/tables.h"

/* While taken, EffectBlankHandler() ends the frame, not ScreenVerticalBlank(). They count: two takes want two gives. */
void EffectBlankTake(void);
void EffectBlankGive(void);
bool EffectBlankTaken(void);
void EffectBlankHandler(void);          /* shows g.sprites and the game's colours, in every frame; no frame is counted, no pad is read */

/* An effect's tiles from `pictures`, 32 bytes each, to TILES_EFFECT, as `blocks` says; a block whose `from` is $FF is emptied. */
void EffectSendPictures(const TileBlock *blocks, int count, const u8 *pictures);

#endif
