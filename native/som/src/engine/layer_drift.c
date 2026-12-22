/* Entering a map: how its two layers follow each other and move by themselves. */
#include <string.h>

#include "engine/map_parts.h"

/* The four motions in a row: the first layer across and down, the second layer across and down. */
enum { MOTIONS = LAYERS * DIRECTIONS };

static LayerMotion *motion_of(int number)
{
    return &g.layer_motion[number / DIRECTIONS][number % DIRECTIONS];
}

/*
 * @routine C2:A7D5 MapDriftSetWave
 * WHAT IT DOES: Sets one direction of a layer to a wave.
 * HOW: Bits 0 to 4 are where the wave starts, in steps of 32 of its 1024; bits 5 to 7 how far it goes, 1 to 8; the high byte how fast it
 * runs, 1 to 256.
 */
static void set_wave(LayerMotion *motion, u16 wave)
{
    motion->wave_at = (u16)((wave & 0x1F) * 32);
    motion->wave_size = (u8)((wave >> 5 & 7) + 1);
    motion->wave_speed = (u16)((wave >> 8) + 1);
    motion->part = 0;
}

/*
 * @routine C2:A765 MapDriftByNumber
 * WHAT IT DOES: Gives one direction of a layer its movement by a number from 0 to 15.
 * HOW: 0 is none. 8 is a slow wave, taken from the frame counter so that it is another one each time. The rest is steady, from 9 on
 * backwards: 1 a third of a dot a frame, 2 half a dot, 3 to 6 one to four dots, 7 eight. An original slip: half a dot also sets the sign
 * of the step, so that 2 goes backwards as 10 does.
 */
static void set_by_number(LayerMotion *motion, int number)
{
    enum { WAVE_BY_CHANCE = 8, WAVE_BITS = 0x13FF, DOT = 256, HALF_A_DOT = 2 };
    static const u16 speeds[8] = { 0, 0x55, DOT / 2, DOT, 2 * DOT, 3 * DOT, 4 * DOT, 8 * DOT };

    if (number == 0)
        return;
    if (number == WAVE_BY_CHANCE) {
        motion->own = MOTION_SWAYING;
        set_wave(motion, g.frame_counter++ & WAVE_BITS);
        return;
    }
    motion->own = MOTION_STEADY;
    motion->speed = speeds[number % 8];
    motion->backwards = number > WAVE_BY_CHANCE || number == HALF_A_DOT;
}

/*
 * @routine C2:A7AD MapDriftByWave
 * WHAT IT DOES: Lets a layer sway across and down.
 * HOW: Two words tell the waves. An original bug: they are read by the number of the whole movement, not by that of the wave, so they are its
 * own four bytes. And the two marks that say so go one motion too far, to the second direction and the one after it; behind the last
 * motion nothing was kept. No movement of either version has a wave.
 */
static void set_by_wave(const LayerMovement *movement, int first)
{
    set_wave(motion_of(first), (u16)(movement->follow | movement->drift[0] << 8));
    set_wave(motion_of(first + 1), (u16)(movement->drift[1] | movement->waves << 8));
    motion_of(first + 1)->own = MOTION_SWAYING;
    if (first + 2 < MOTIONS)
        motion_of(first + 2)->own = MOTION_SWAYING;
}

/*
 * @routine C2:A6C9 MapDriftSetUp
 * WHAT IT DOES: Sets up how the layers of a map follow each other and move by themselves, by g.layer_movement.
 * HOW: If the layer's digit of the last byte is not 0 the layer sways; else it has a number for each direction. A layer the map does not
 * have gets nothing.
 */
void MapDriftSetUp(void)
{
    enum { WAY = 3, DIGIT = 0x0F };
    const LayerMovement *movement = &data.layer_movements[g.layer_movement];
    const bool there[LAYERS] = { g.layer_1_tiles_x != 0, g.layer_2_tiles_x != 0 };

    memset(g.layer_motion, 0, sizeof g.layer_motion);
    for (int i = 0; i < MOTIONS; i++) {
        if (there[i / DIRECTIONS])
            motion_of(i)->follows = (FollowWay)(movement->follow >> 2 * i & WAY);
    }
    for (int layer = 0; layer < LAYERS; layer++) {
        int first = layer * DIRECTIONS;
        if (!there[layer])
            continue;
        if ((movement->waves >> 4 * layer & DIGIT) != 0) {
            set_by_wave(movement, first);
        } else {
            set_by_number(motion_of(first + ACROSS), movement->drift[layer] & DIGIT);
            set_by_number(motion_of(first + DOWN), movement->drift[layer] >> 4);
        }
    }
}
