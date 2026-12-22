/* The ball thrown by the boss that comes out of the ground: it bounces after a character and bursts. */
#include "som.h"

enum { COLOUR_ROW_15 = 0x000F, BURST_PALETTE = 0x0048, FASTEST = 2 };

/* Gives row 15 of the colours back to the boss: three palettes for each variant, from $22 on. */
static void colours_of_boss(u16 boss)
{
    u16 palette = (u16)(rd16(actor_variant + boss) << 1);
    bool carry = false;

    palette = add16(palette, rd16(actor_variant + boss), &carry);
    palette = add16(palette, 0x0022, &carry);
    (void)EffectColorsSet(palette, COLOUR_ROW_15);
}

/*
 * @routine C2:4F7D EnemyBallUpdate
 * WHAT IT DOES: Runs the thrown ball.
 * HOW: The place on the ground becomes the place on the screen; the state picks one of three routines.
 * WAITS: no.
 * Entry: self, the ball's record. Exit: true when the actor is to go.
 */
bool EnemyBallUpdate(u16 self)
{
    wr16(actor_screen_y + self, rd16(actor_map_y + self));
    return EnemyBallStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:4F91 EnemyBallStart
 * WHAT IT DOES: First frame of the ball: height 128, no speed, with its shadow and its bouncing movement.
 * HOW: Animation $75. $C4 and $C6 are the upward speed, 16 to begin with. The shadow is an actor of its own.
 * Row 15 of the colours goes to a palette by the boss's variant.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyBallStart(void)
{
    u16 self = rd16(actor_now);

    (void)inc16(actor_state + self);
    wr16(actor_altitude + self, 0x0080);
    wr16(actor_in_use + self, 1);
    wr16(actor_screen_y + self, rd16(actor_map_y + self));
    ActorSetAnimation(0x0075, self);
    wr16(actor_shadow_size + self, 0);
    wr16(actor_move_routine + self, at_EnemyBallBounce);
    wr16(actor_speed_x_part + self, 0);
    wr16(actor_speed_x + self, 0);
    wr16(actor_speed_y_part + self, 0);
    wr16(actor_speed_y + self, 0);
    wr16(actor_rise_part + self, 0);
    wr16(actor_rise + self, 0x0010);
    ActorMakeShadow(1, self);
    self = rd16(actor_now);
    colours_of_boss(rd16(actor_owner + self));
    return false;
}

/*
 * @routine C2:4FEB EnemyBallChase
 * WHAT IT DOES: Steers the bouncing ball after its character, and lets it burst when it is over him.
 * HOW: While it is 32 dots or more away, or 64 or more high, the direction picks a gain of speed across and
 * down from a table at DC:E663; the speed is held to two dots a frame. Else animation $170 begins on the
 * ground, without movement and shadow.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyBallChase(void)
{
    u16 self = rd16(actor_now);
    u16 away = ActorDistanceToHero((u8)rd16(actor_nearest_hero + self)).a;
    u16 direction;

    self = rd16(actor_now);
    if (away >= 0x0020 || rd16(actor_altitude + self) >= 0x0040) {
        direction = ActorHeroDirection8((u8)rd16(actor_nearest_hero + self)).a;
        self = rd16(actor_now);
        wr16(actor_hero_direction + self, direction);
        wr16(setup_progress, FASTEST);
        wr16(actor_scratch_pointer + 1, 0xDC00);
        wr16(actor_scratch_pointer, 0xE663);
        ActorSpeedUpTowards(self);
        return false;
    }
    (void)inc16(actor_state + self);
    wr16(actor_shadow_size + self, 0);
    wr16(actor_move_routine + self, 0);
    wr16(actor_altitude + self, 0);
    wr16(actor_script_place + self, 0);
    ActorSetAnimation(0x0170, self);
    (void)EffectColorsSet(BURST_PALETTE, COLOUR_ROW_15);
    return false;
}

/*
 * @routine C2:5041 EnemyBallBurst
 * WHAT IT DOES: The burst hits a character once; when it is over the boss is told and the ball goes.
 * HOW: $B2 remembers the hit. At the end the colours go back and $B8 of the boss is set. Original bug: when
 * the character touched was already hit by this boss, the look for a hit hands back his number in place of
 * the ball's record, and the end of the animation and the boss are then read from the start of work RAM in
 * that frame.
 * WAITS: no.
 * Entry: nothing. Exit: true when the actor is to go.
 */
bool EnemyBallBurst(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_script_place + self) == 0) {
        struct r_x16_c hit = ActorOwnerHitsHero();

        self = hit.x;
        if (hit.c) {
            wr16(actor_script_place + self, 1);
        }
    }
    if (rd16(actor_animation_runs + self) != 0) {
        return false;
    }
    colours_of_boss(rd16(actor_owner + self));
    self = rd16(actor_now);
    wr16(actor_attack_choice + rd16(actor_owner + self), 1);
    return true;
}

/*
 * @routine C2:507D EnemyBallBounce
 * WHAT IT DOES: Movement of the ball each frame: up and down, and across the ground.
 * HOW: Height and upward speed are a whole part and a fraction. Below the ground the height becomes 0, the
 * speed turns round and sound $1C is heard. Then the common movement along the ground, and the upward speed
 * loses one dot a frame.
 * WAITS: no.
 * Entry: self, the ball's record. Exit: nothing.
 */
void EnemyBallBounce(u16 self)
{
    bool carry = false;
    u16 part = rd16(actor_altitude_part + self);
    u16 height;

    wr16(actor_altitude_part + self, add16(part, rd16(actor_rise_part + self), &carry));
    height = rd16(actor_altitude + self);
    height = add16(height, rd16(actor_rise + self), &carry);
    if (height & 0x8000) {
        SoundActorEffect(0x1C, 0x000F);
        self = rd16(actor_now);
        wr16(actor_rise + self, (u16)((rd16(actor_rise + self) ^ 0xFFFF) + 1));
        height = 0;
    }
    wr16(actor_altitude + self, height);
    self = ActorMoveChoosing(rd16(word_zero), self);
    wr16(actor_rise + self, (u16)(rd16(actor_rise + self) - 1));
}
