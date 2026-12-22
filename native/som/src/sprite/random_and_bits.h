/* random_and_bits.h: small helpers of the animations' scripts. */
#ifndef SOM_SPRITE_RANDOM_AND_BITS_H
#define SOM_SPRITE_RANDOM_AND_BITS_H

#include "system/types.h"

u8 SpriteRandom(void);                          /* a byte from the game's one source, StatusRandom */
int SpriteHighestBit(u16 bits);                 /* number of the highest bit that is set, 0 to 15; -1 for none (the original: $FF) */

#endif
