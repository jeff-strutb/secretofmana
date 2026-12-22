/* number_show.h: numbers over the heads of objects. */
#ifndef SOM_NUMBER_SHOW_H
#define SOM_NUMBER_SHOW_H

#include "system/state.h"

void EffectNumberStart(Actor *a, u16 number);   /* its colours are a->effect_colours; nothing while a spell is on it. A hero's hit points are shown anew */
void EffectNumberColours(Actor *a);             /* this frame's colours, by a->number_swing */
void EffectTilesEmpty(Actor *a);                /* the first 16 of the held tiles become empty */

#endif
