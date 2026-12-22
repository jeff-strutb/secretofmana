/*
 * color_sets.h: the 16 sets of 16 colours the picture is painted with, and the slow change of a set, or of one of its
 * colours, into another. Sets 0 to 7 are the layers' (g.screen_palettes), 8 to 15 the sprites' (g.sprite_palettes).
 */
#ifndef SOM_ACTOR_COLOR_SETS_H
#define SOM_ACTOR_COLOR_SETS_H

#include "system/state.h"

enum { COLOUR_SETS = 16, SET_COLOURS = 16 };

u16 *EffectColourSet(int set);                      /* the 16 colours of a set as they are now */

/* `colours` is a number of data.color_lists. The first also notes it in g.colour_row_palettes, from where a set is
   loaded again after a flash or another screen; the second is for a change that is to go away again. */
void EffectColorsSet(int colours, int set);
void EffectColorsCopy(int colours, int set);

/* Turns a run of colours of a set round: each moves up a place, the last becomes the first. */
void EffectColoursTurn(int set, int first, int last);

/* Starts a fade of a whole set, or of one colour of it, to the colours of a list: an actor without a picture that takes
   some frames to get ready and then `steps` for the change. Gives that actor, or NULL when none was free. */
Actor *EffectFadeStart(int steps, int colours, int set);
void EffectFadeColourStart(int steps, int colours, int set, int colour);

#endif
