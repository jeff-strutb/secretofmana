/* Scrolling the two layers of a map: after the heroes, and by themselves. */
#include "engine/map_scroll.h"

#include <stdlib.h>

#include "engine/map_parts.h"

enum { SHOWN_ROUND = 512 };             /* dots of a layer's tile map */

/*
 * @routine C0:DBDA MapScrollFirstAcross
 * @routine C0:DC18 MapScrollFirstDown
 * @routine C0:DC56 MapScrollSecondAcross
 * @routine C0:DC99 MapScrollSecondDown
 * WHAT IT DOES: Scrolls a layer to the side, or up or down, by g.scroll_step_x or g.scroll_step_y.
 * HOW: Its place on the map, which joins up with itself, and its place in the tile map. No step is longer than 15 dots, but for one of the
 * first layer to the left, up to 127. A second layer only when there is one.
 */
static void scroll_layer(int which, int direction)
{
    enum { MOST = 0x0F, MOST_FIRST_LEFT = 0x7F };
    MapLayer layer = MapLayerOf(which);
    int step = direction == ACROSS ? g.scroll_step_x : g.scroll_step_y;
    u16 *place = direction == ACROSS ? layer.scroll_x : layer.scroll_y;
    u16 *shown = direction == ACROSS ? layer.shown_x : layer.shown_y;
    u16 size = direction == ACROSS ? *layer.wrap_width : *layer.wrap_height;

    if (which == SECOND_LAYER && g.layer_2_scrolls == 0)
        return;
    if (step >= 0) {
        int by = step & MOST;
        int at = *place + by;
        *place = (u16)(at >= size ? at - size : at);
        *shown = (u16)((*shown + by) % SHOWN_ROUND);
    } else {
        int by = -step & (which == FIRST_LAYER && direction == ACROSS ? MOST_FIRST_LEFT : MOST);
        int at = *place - by;
        *place = (u16)(at < 0 ? at + size : at);
        *shown = (u16)((*shown + SHOWN_ROUND - by) % SHOWN_ROUND);
    }
}

/*
 * @routine C0:DAEB MapScrollFollowStep
 * WHAT IT DOES: Makes the step of the layer that follows from that of the layer that leads.
 * HOW: Not at all, at half the speed, the same or twice the speed. At half speed a step of 1 gives 1 and 0 by turns. False when the
 * layer stays.
 */
static bool follow_step(LayerMotion *motion, s16 *step)
{
    enum { SIZE = 0x7F };
    int size = abs(*step) & SIZE;

    switch (motion->follows) {
    case FOLLOWS_NOT:
        return false;
    case FOLLOWS_ALIKE:
        return true;
    case FOLLOWS_AT_HALF:
        size /= 2;
        if (size == 0)
            size = ++motion->half_steps & 1;
        break;
    case FOLLOWS_AT_DOUBLE:
        size = size * 2 & SIZE;
        break;
    }
    *step = (s16)(*step < 0 ? -size : size);
    return true;
}

/* One layer goes by the steps, then the other after it, by steps of its own that replace them. */
static void scroll_led_by(int leader)
{
    int other = leader == FIRST_LAYER ? SECOND_LAYER : FIRST_LAYER;

    if (g.scroll_step_x != 0)
        scroll_layer(leader, ACROSS);
    if (g.scroll_step_y != 0)
        scroll_layer(leader, DOWN);
    if (g.scroll_step_x != 0 && follow_step(&g.layer_motion[other][ACROSS], &g.scroll_step_x))
        scroll_layer(other, ACROSS);
    if (g.scroll_step_y != 0 && follow_step(&g.layer_motion[other][DOWN], &g.scroll_step_y))
        scroll_layer(other, DOWN);
}

/*
 * @routine C0:DA81 MapScrollFirstLeads
 * WHAT IT DOES: Scrolls the first layer and lets the second follow.
 */
void MapScrollFirstLeads(void)
{
    scroll_led_by(FIRST_LAYER);
}

/*
 * @routine C0:DA6E MapScrollAfterHero
 * @routine C0:DAB6 MapScrollSecondLeads
 * WHAT IT DOES: Scrolls the map after a hero's step.
 * HOW: Nothing while the map is being left or entered, or without a door's number. The layer the hero walks on follows him exactly; the
 * other follows it in its own way.
 */
void MapScrollAfterHero(bool on_second_layer)
{
    if (g.leave_state != 0 || g.door_number == 0)
        return;
    scroll_led_by(on_second_layer ? SECOND_LAYER : FIRST_LAYER);
}

/*
 * @routine C0:DB48 MapScrollSway
 * WHAT IT DOES: The step of a layer that goes to and fro.
 * HOW: The angle grows by the wave's speed, 1024 to the full turn. The sine comes from a quarter wave of 256 steps, gone through backwards
 * in every second quarter, times the size of the wave. The 256ths of a dot add up; of the dots no more than 8 are used. An original slip:
 * at the very top of the wave the backward index 256 comes out as 0, so that one frame has no swing.
 */
static int sway_step(LayerMotion *motion)
{
    enum { TURN = 1024, QUARTER = 256, BACKWARDS_IN_QUARTER = 0x100, OTHER_WAY = 0x200, MOST = 8 };

    motion->wave_at = (u16)((motion->wave_at + motion->wave_speed) % TURN);
    int index = motion->wave_at % QUARTER;
    if (motion->wave_at & BACKWARDS_IN_QUARTER)
        index = (QUARTER - index) % QUARTER;
    int parts = data.quarter_sine[index] * motion->wave_size;
    int gathered = motion->part + parts % 256;
    motion->part = (u8)gathered;
    int dots = parts / 256 + gathered / 256;
    if (dots > MOST)
        dots = MOST;
    return motion->wave_at & OTHER_WAY ? -dots : dots;
}

/*
 * @routine C0:DB9E MapScrollSteady
 * WHAT IT DOES: The step of a layer that moves on at an even speed.
 */
static int steady_step(LayerMotion *motion)
{
    int gathered = motion->part + motion->speed;
    motion->part = (u8)gathered;
    int dots = gathered / 256;
    return motion->backwards ? -dots : dots;
}

/*
 * @routine C0:DB1E MapScrollByItself
 * @routine C0:DBBA MapScrollStep
 * WHAT IT DOES: Moves the layers that move by themselves: water, clouds and the like.
 */
void MapScrollByItself(void)
{
    for (int layer = 0; layer < LAYERS; layer++) {
        for (int direction = 0; direction < DIRECTIONS; direction++) {
            LayerMotion *motion = &g.layer_motion[layer][direction];
            if (motion->own == MOTION_NONE)
                continue;
            int step = motion->own == MOTION_STEADY ? steady_step(motion) : sway_step(motion);
            if (step == 0)
                continue;
            if (direction == ACROSS)
                g.scroll_step_x = (s16)step;
            else
                g.scroll_step_y = (s16)step;
            scroll_layer(layer, direction);
        }
    }
}
