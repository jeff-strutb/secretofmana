/* effect_pictures.h: the tiles and colours of what an object holds or is under. */
#ifndef SOM_EFFECT_PICTURES_H
#define SOM_EFFECT_PICTURES_H

#include "data/tables.h"
#include "system/state.h"

/* A row of data.effect_colours becomes the object's few colours. */
void EffectColoursLoad(Actor *a, u8 row);
void EffectColoursOfEffect(Actor *a);           /* row a->effect_colours */
void EffectColoursOfWeapon(Actor *a);           /* row a->colours */

/* The digits of the numbers over the heads: 50 tiles from tile 64 of the object's room on. */
void EffectPictureDigits(Actor *a);
/*
 * The 64 tiles all gathering of power has, from tile 64 of the room on, and the colours of the effect. Also
 * EffectPictureGatherFar. The four tiles the round of light takes for its sparks are 79 to 82 of the second hero's room,
 * which are 15 to 18 of these: ObjectTile(&g.actors[GIRL], 79).
 */
void EffectPictureGather(Actor *a);

/* ---- for the spells and items ---- */
void EffectPictureCast(Actor *hero, int picture);       /* CastingLook.picture, with the colours of the effect */
void EffectPictureOpen(Actor *a, const EffectPicture *picture);         /* EffectPictureOfSpell, EffectPictureOfItem */
const EffectPicture *EffectSpellPicture(int spell, int level, bool on_several);
const SpellLook *EffectSpellLook(int spell, int level, bool on_several);

#endif
