/* effect_colours.h: the colours of a running spell effect, for effect_run.c and effect_start.c alone. */
#ifndef SOM_SPRITE_EFFECT_COLOURS_H
#define SOM_SPRITE_EFFECT_COLOURS_H

#include "sprite/effects.h"

void EffectColoursOpen(EffectLook look, Effect *effect);
void EffectColoursStep(EffectColours *colours);         /* a frame of them */
void EffectColoursClose(Effect *effect);

#endif
