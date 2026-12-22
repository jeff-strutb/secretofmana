/* Actors that do nothing but move colours while a boss is there. */
#include "som.h"

enum { FADE_STEPS = 3, ONE_COLOUR = 0x8F0D, WHOLE_ROW_15 = 0x000F, ARMS_GROWN = 4 };

/* Goes on to the next state with the frame count at 0. */
static bool next_state(void)
{
    u16 self = rd16(actor_now);

    (void)inc16(actor_state + self);
    wr16(actor_frames + self, 0);
    return false;
}

/* Goes back to the state before with the frame count at 0. */
static bool last_state(void)
{
    u16 self = rd16(actor_now);

    (void)dec16(actor_state + self);
    wr16(actor_frames + self, 0);
    return false;
}

/* Every sixth frame: true when it is time for the colour to start changing. */
static bool sixth_frame(void)
{
    u16 self = rd16(actor_now);

    return rd16(actor_frames + self) == 0x0006;
}

/* The number of the first of a boss's palettes, less its base: five for each variant. */
static u16 five_times_variant(u16 self, bool *carry)
{
    u16 fourfold = (u16)(rd16(actor_variant + self) << 2);

    *carry = false;
    return add16(fourfold, rd16(actor_variant + self), carry);
}

/* True when the state of the boss that made this actor has reached 4, the one after it makes its arms. */
static bool boss_grew_its_arms(u16 self)
{
    return rd16(actor_state + rd16(actor_start_routine + self)) >= ARMS_GROWN;
}

/*
 * @routine C2:415D EnemyShineUpdate
 * WHAT IT DOES: Runs the actor that sends four colours round in a ring.
 * HOW: Its state picks one of two routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the actor is to go, here never.
 */
bool EnemyShineUpdate(u16 self)
{
    return EnemyShineStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:4169 EnemyShineStart
 * WHAT IT DOES: First frame of the actor with the ring of colours.
 * HOW: Next state, frame count 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyShineStart(void)
{
    return next_state();
}

/*
 * @routine C2:4173 EnemyShineTurn
 * WHAT IT DOES: Moves four colours on by one place each frame.
 * HOW: Colours 12 to 15 of row 14 of the palettes in work RAM: the first is kept, 15 goes to 12, 14 to 15,
 * 13 to 14, and the kept one to 13. Done when the frame count is 1, which is then set back to 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyShineTurn(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) == 1) {
        wr16(actor_scratch_1, rd16(shine_colour_1));
        wr16(shine_colour_1, rd16(shine_colour_4));
        wr16(shine_colour_4, rd16(shine_colour_3));
        wr16(shine_colour_3, rd16(shine_colour_2));
        wr16(shine_colour_2, rd16(actor_scratch_1));
        self = rd16(actor_now);
        wr16(actor_frames + self, 0);
    }
    return false;
}

/*
 * @routine C2:41A0 EnemyPulseUpdate
 * WHAT IT DOES: Runs the actor that makes one colour go to and fro.
 * HOW: Its state picks one of three routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the actor is to go, here never.
 */
bool EnemyPulseUpdate(u16 self)
{
    return EnemyPulseStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:41AE EnemyPulseStart
 * WHAT IT DOES: First frame of the actor with the pulsing colour.
 * HOW: Next state, frame count 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyPulseStart(void)
{
    return next_state();
}

/*
 * @routine C2:41B8 EnemyPulseForth
 * WHAT IT DOES: Sends the pulsing colour one way.
 * HOW: Six frames after the last change a fade of three steps starts for colour 15 of row 13, towards
 * palette $15; then comes the state for the way back.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyPulseForth(void)
{
    if (!sixth_frame()) {
        return false;
    }
    (void)EffectFadeStart(FADE_STEPS, 0x0015, ONE_COLOUR);
    return next_state();
}

/*
 * @routine C2:41D8 EnemyPulseBack
 * WHAT IT DOES: Sends the pulsing colour the other way.
 * HOW: As the way forth, towards palette $12, and back to the state before.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyPulseBack(void)
{
    if (!sixth_frame()) {
        return false;
    }
    (void)EffectFadeStart(FADE_STEPS, 0x0012, ONE_COLOUR);
    return last_state();
}

#if JP
/*
 * @routine_jp C2:41CC EnemyPulseSecondUpdate
 * WHAT IT DOES: Runs a second actor with a pulsing colour, for other palettes.
 * HOW: Its state picks one of three routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the actor is to go, here never.
 */
bool EnemyPulseSecondUpdate(u16 self)
{
    return EnemyPulseSecondStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine_jp C2:41DA EnemyPulseSecondStart
 * WHAT IT DOES: First frame of the second actor with a pulsing colour.
 * HOW: Next state, frame count 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyPulseSecondStart(void)
{
    return next_state();
}

/*
 * @routine_jp C2:41E4 EnemyPulseSecondForth
 * WHAT IT DOES: Sends the second pulsing colour one way.
 * HOW: Six frames after the last change a fade of three steps starts for colour 15 of row 13, towards
 * palette $19, and the next state comes.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyPulseSecondForth(void)
{
    if (!sixth_frame()) {
        return false;
    }
    (void)EffectFadeStart(FADE_STEPS, 0x0019, ONE_COLOUR);
    return next_state();
}

/*
 * @routine_jp C2:4204 EnemyPulseSecondBack
 * WHAT IT DOES: Sends the second pulsing colour the other way.
 * HOW: As the way forth, towards palette $16, and back to the state before.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyPulseSecondBack(void)
{
    if (!sixth_frame()) {
        return false;
    }
    (void)EffectFadeStart(FADE_STEPS, 0x0016, ONE_COLOUR);
    return last_state();
}
#endif

/*
 * @routine C2:50BA EnemyRootedGlowUpdate
 * WHAT IT DOES: Runs the actor that makes the rooted boss's row of colours go to and fro.
 * HOW: Its state picks one of three routines. Only a routine nothing calls makes this actor.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the actor is to go.
 */
bool EnemyRootedGlowUpdate(u16 self)
{
    return EnemyRootedGlowStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:50C8 EnemyRootedGlowStart
 * WHAT IT DOES: Works out the two palettes the glow goes between.
 * HOW: Five times the variant and $22 or $20; the second sum takes the first one's carry, which is 0. They
 * are kept in $B0 and $B2.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyRootedGlowStart(void)
{
    u16 self = rd16(actor_now);
    bool carry;

    (void)inc16(actor_state + self);
    wr16(actor_owner + self, (u16)(five_times_variant(self, &carry) + 0x0022));
    u16 first = five_times_variant(self, &carry);
    wr16(actor_script_place + self, add16(first, 0x0020, &carry));
    return false;
}

/*
 * @routine C2:50EE EnemyRootedGlowForth
 * WHAT IT DOES: Sends the glow one way.
 * HOW: Twelve frames after the last change row 15 starts to fade in eight steps to the palette in $B0. If the
 * boss's state is 4 or more the actor goes.
 * WAITS: no.
 * Entry: nothing. Exit: true when the actor is to go.
 */
bool EnemyRootedGlowForth(void)
{
    u16 self = rd16(actor_now);

    if (boss_grew_its_arms(self)) {
        return true;
    }
    self = rd16(actor_now);
    if (rd16(actor_frames + self) != 0x000C) {
        return false;
    }
    (void)EffectFadeStart(8, rd16(actor_owner + self), WHOLE_ROW_15);
    return next_state();
}

/*
 * @routine C2:511F EnemyRootedGlowBack
 * WHAT IT DOES: Sends the glow the other way.
 * HOW: As the way forth, with the palette in $B2, and back to the state before.
 * WAITS: no.
 * Entry: nothing. Exit: true when the actor is to go.
 */
bool EnemyRootedGlowBack(void)
{
    u16 self = rd16(actor_now);

    if (boss_grew_its_arms(self)) {
        return true;
    }
    self = rd16(actor_now);
    if (rd16(actor_frames + self) != 0x000C) {
        return false;
    }
    (void)EffectFadeStart(8, rd16(actor_script_place + self), WHOLE_ROW_15);
    return last_state();
}
