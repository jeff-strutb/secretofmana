/* color_sets.c: the 16 sets of 16 colours the picture is painted with, and what fills them. */
#include "actor/color_sets.h"

#include <string.h>

#include "data/data.h"

enum { LAYER_SETS = 8 };

u16 *EffectColourSet(int set)
{
    if (set < LAYER_SETS)
        return g.screen_palettes + set * SET_COLOURS;
    return g.sprite_palettes + (set - LAYER_SETS) * SET_COLOURS;
}

/*
 * @routine C2:26AC EffectColorsLoad
 * @routine C2:26F9 EffectColorsSet
 * WHAT IT DOES: Puts a list of 16 colours into one of the sets and notes that it is there.
 */
void EffectColorsSet(int colours, int set)
{
    g.colour_row_palettes[set] = (u8)colours;
    EffectColorsCopy(colours, set);
}

/*
 * @routine C2:2700 EffectColorsCopy
 * WHAT IT DOES: Copies a list of 16 colours into one of the sets without noting it.
 */
void EffectColorsCopy(int colours, int set)
{
    memcpy(EffectColourSet(set), data_at(SET_COLOUR_LISTS, data.color_lists[colours]), SET_COLOURS * sizeof(u16));
}

void EffectColoursTurn(int set, int first, int last)
{
    u16 *colours = EffectColourSet(set);
    u16 kept = colours[last];

    for (int i = last; i > first; i--)
        colours[i] = colours[i - 1];
    colours[first] = kept;
}
