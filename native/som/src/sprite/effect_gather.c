/* Spell effects: the five lights that close in on a target, effect number 3, spell $25. */
#include "sprite/effects.h"

#include "sprite/effect_angles.h"

enum { FLIGHTS = 50, FLIGHT_FRAMES = 20, FLIGHT_STEPS = 210, NO_FLIGHT = -0x8000 };
enum { DOT = 256 };                                 /* places are kept in 256ths of a dot */

/*
 * @routine D3:EA93 EffectGatherLaunch
 * WHAT IT DOES: Sends one light on a new flight to the target, from a random side.
 * HOW: The start is one of 16 points on a circle of $60 dots round the target. In the frame n of its flight, counted from
 * 1, a light goes n steps, so 20 frames are 210 steps. The part of a dot at which the flight before ended is kept. With no
 * flights left the light waits for good.
 */
static void launch(EffectGather *gather, EffectLight *light)
{
    enum { DISTANCE = 0x60, POINTS = 0xF0, ANY = 256 };
    int across, down;
    u8 angle;

    if (gather->flights_left == 0) {
        light->frame = NO_FLIGHT;
        return;
    }
    gather->flights_left--;
    light->frame = 0;
    angle = (u8)(EffectRandomBelow(ANY) & POINTS);
    down = EffectSineTimesLong(angle, DISTANCE);
    across = EffectCosineTimesLong(angle, DISTANCE);
    light->x = (gather->target.x + across) * DOT + (light->x & (DOT - 1));
    light->y = (gather->target.y + down) * DOT + (light->y & (DOT - 1));
    light->speed_x = -(across * DOT / FLIGHT_STEPS);
    light->speed_y = -(down * DOT / FLIGHT_STEPS);
}

/*
 * @routine D3:EC44 EffectGatherMovePiece
 * WHAT IT DOES: Moves one light on by a frame and draws it; true if it was in flight, false if it waited.
 * HOW: A light that waits is hidden and its wait counted up to 0. One in flight goes one step more than in the frame before,
 * so it falls faster and faster into the target. Its picture is one of five, by the square of the frame. After 20 frames it
 * is sent out again.
 */
static bool move_light(EffectGather *gather, EffectLight *light)
{
    enum { FRAMES_A_SHAPE = 2 * 37 };

    if (light->frame < 0) {
        light->frame++;
        EffectSpriteHide(light->sprite);
        return false;
    }
    light->x += light->speed_x * (light->frame + 1);
    light->y += light->speed_y * (light->frame + 1);
    EffectSpritePieceDraw(light->sprite, data.light_shapes[light->frame * light->frame / FRAMES_A_SHAPE],
                          light->x >> 8, light->y >> 8);
    light->frame++;
    if (light->frame >= FLIGHT_FRAMES)
        launch(gather, light);
    return true;
}

/*
 * @routine D3:ED0D EffectGatherStep
 * WHAT IT DOES: Moves the five lights at one target on by a frame. It is over when all of them wait and no flight is left.
 */
static bool gather_step(EffectPart *part)
{
    EffectGather *gather = &part->own.gather;
    bool in_flight = false;

    for (int i = 0; i < EFFECT_LIGHTS; i++) {
        if (move_light(gather, &gather->lights[i]))
            in_flight = true;
    }
    return in_flight || gather->flights_left != 0;
}

/*
 * @routine D3:EC03 EffectGatherClose
 * WHAT IT DOES: Gives back the sprites of the lights at one target.
 */
static void gather_end(EffectPart *part)
{
    for (int i = 0; i < EFFECT_LIGHTS; i++)
        EffectSpriteFree(part->own.gather.lights[i].sprite);
}

/*
 * @routine D3:EB83 EffectGatherMake
 * WHAT IT DOES: Makes the five lights at one target.
 * HOW: Each is sent on its first flight, with a random wait of up to 127 frames before it. An original slip: the lights keep
 * the first sprite palette whoever casts.
 */
static void make_lights(EffectPart *part)
{
    enum { LONGEST_WAIT = 128 };
    EffectGather *gather = &part->own.gather;

    part->step = gather_step;
    part->end = gather_end;
    gather->flights_left = FLIGHTS;
    gather->target = EffectActorPlace(part->target);
    for (int i = 0; i < EFFECT_LIGHTS; i++) {
        EffectLight *light = &gather->lights[i];

        light->sprite = EffectSpriteTake();
        launch(gather, light);
        light->frame = (s16)-EffectRandomBelow(LONGEST_WAIT);
    }
}

/*
 * @routine D3:EA04 EffectGatherOpen
 * WHAT IT DOES: Starts the lights that close in on every target; when the effect is shown the second time, starts the stars
 * in their place.
 */
void EffectGatherOpen(Effect *effect)
{
    if (effect->once_more) {
        EffectStarOpen(effect);
        effect->once_more = false;
        return;
    }
    (void)EffectPicturesOpen(LOOK_GATHER, effect);
    effect->once_more = true;
    effect->frames_most = 0;
    for (int i = 0; i < effect->targets; i++)
        make_lights(&effect->parts[i]);
}
