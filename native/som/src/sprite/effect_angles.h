/* effect_angles.h: sines and cosines for the spell effects. A full turn is 256 steps: 0 right, 64 down. */
#ifndef SOM_SPRITE_EFFECT_ANGLES_H
#define SOM_SPRITE_EFFECT_ANGLES_H

#include "system/types.h"

/* an amount of 0 to 127 times the sine or cosine, in 256ths */
int EffectSineTimes(u8 angle, int amount);
int EffectCosineTimes(u8 angle, int amount);

/* An amount of 0 to 128 times the sine or cosine, in whole numbers, rounded down. The original also took larger and
   negative amounts and got some of them wrong; every caller gives a fixed distance of $30 or $60. */
int EffectSineTimesLong(u8 angle, int amount);
int EffectCosineTimesLong(u8 angle, int amount);

#endif
