/*
 * effect_two_pictures.h: spell effect number 2: a large picture at each target that changes between two frames.
 */
#ifndef SOM_EFFECT_TWO_PICTURES_H
#define SOM_EFFECT_TWO_PICTURES_H

#include "sprite/effect_kinds.h"

enum { EFFECT_TWO_PICTURES_PIECES = 16 };

typedef struct EffectTwoPictures {      /* at one target */
    EffectSprite *sprites[EFFECT_TWO_PICTURES_PIECES];
    EffectPlace target;
    bool second;                /* the frame shown next; targets with an odd number begin with the second */
} EffectTwoPictures;

/* Loads the pictures and sets a part at every target, for 270 frames; one time in 64 it is EffectGustOpen() instead. */
void EffectKind2Open(Effect *effect);

#endif
