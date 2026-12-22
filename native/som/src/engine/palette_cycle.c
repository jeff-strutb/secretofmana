/* Moving colours of objects that glow or shimmer. */
#include "engine/screen_colours.h"

#include "data/data.h"

/* One step through the sets of colours from the first to the last: then from the first again, or back the way it came. */
static u8 next_set(ColourCycle *cycle)
{
    if (!(cycle->flags & CYCLE_ON_WAY_BACK)) {
        if (cycle->now < cycle->last)
            return ++cycle->now;
        if (!(cycle->flags & CYCLE_BACK_AND_FORTH)) {
            cycle->now = cycle->first;
            return cycle->now;
        }
        cycle->now--;
    } else {
        if (cycle->now > cycle->first)
            return --cycle->now;
        cycle->now++;
    }
    cycle->flags ^= CYCLE_ON_WAY_BACK;
    return cycle->now;
}

static void copy_set(u16 *to, const u16le *sets, int set, int colours)
{
    for (int i = 0; i < colours; i++)
        to[i] = sets[set * colours + i];
}

/*
 * @routine C0:EDA8 EffectRotateColours
 * WHAT IT DOES: Turns a stretch of colours round by one place.
 * HOW: Every colour takes the next one's value and the last takes the first one's. A stretch of only one colour changes places
 * with the colour behind it. The numbers of both ends count from `colours`; only their low four bits do.
 */
static void rotate(u16 *colours, const ColourCycle *cycle)
{
    int at = cycle->first & 0x0F;
    int last = cycle->now & 0x0F;
    u16 first = colours[at];

    do {
        colours[at] = colours[at + 1];
        at++;
    } while (at < last);
    colours[at] = first;
}

/*
 * @routine C0:ED08 EffectCyclePalette
 * WHAT IT DOES: Moves the colours of an object's whole palette one step on, every fourth frame.
 * HOW: Colours that turn round are counted from the palette's first one, which is not drawn.
 */
void EffectCyclePalette(Actor *a)
{
    enum { EVERY_FOURTH = 3, OBJECT_COLOURS = 15 };

    if (g.frame_counter & EVERY_FOURTH)
        return;
    if (a->palette_cycle.flags & CYCLE_TURNS_ROUND)
        rotate(&g.sprite_palettes[a->colours_at - 1], &a->palette_cycle);
    else
        copy_set(&g.sprite_palettes[a->colours_at], data.object_colour_sets, next_set(&a->palette_cycle), OBJECT_COLOURS);
}

/*
 * @routine C0:EDD7 EffectCyclePart
 * WHAT IT DOES: Moves a few colours of an object's palette one step on, at a speed of their own.
 */
void EffectCyclePart(Actor *a)
{
    enum { FEW_COLOURS = 5 };

    if (a->colour_pace != 0) {
        if (a->colour_wait != 0) {
            a->colour_wait--;
            return;
        }
        a->colour_wait = a->colour_pace;
    }
    if (a->part_cycle.flags & CYCLE_TURNS_ROUND)
        rotate(a->few_colours_at, &a->part_cycle);
    else
        copy_set(a->few_colours_at, data.effect_colours, next_set(&a->part_cycle), FEW_COLOURS);
}
