/* Two actors that only change colours of the scenery: a glow and a run of colours. */
#include "som.h"

/*
 * @routine C2:8A91 EffectGlowUpdate
 * WHAT IT DOES: Runs the glow's state for this frame.
 * HOW: The state number ($94) picks the routine: start or cycle.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: false, the glow stays.
 */
bool EffectGlowUpdate(u16 self)
{
    return EffectGlowStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:8A9D EffectGlowStart
 * WHAT IT DOES: State 0: sets the glow up at a fixed place and starts the cycle.
 * HOW: Place 192, 192, animation $173, step 0, fields $70 at 8 and $22 at 0; then runs the cycle at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the glow stays.
 */
bool EffectGlowStart(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_map_x + self, 0x00C0);
    wr16(actor_map_y + self, 0x00C0);
    inc16(actor_state + self);
    wr16(actor_in_use + self, 1);
    ActorSetAnimation(0x0173, self);
    wr16(actor_owner + self, 0);
    wr16(actor_flags + self, 8);
    wr16(actor_screen_y + self, 0);
    return EffectGlowCycle();
}

/*
 * @routine C2:8AC6 EffectGlowCycle
 * WHAT IT DOES: State 1: loads the next palette of the glow every second frame.
 * HOW: Six palette numbers in a table ($7E up to $81 and back) go round into colour set 14.
 * WAITS: no.
 * Entry: nothing. Exit: false, the glow stays.
 */
bool EffectGlowCycle(void)
{
    enum { STEPS = 6, COLOUR_SET = 14 };
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 2) {
        u16 step = rd16(actor_owner + self);

        (void)EffectColorsSet(rd16(glow_palettes + step) & 0x00FF, COLOUR_SET);
        self = rd16(actor_now);
        wr16(actor_frames + self, 0);
        inc16(actor_owner + self);
        if (rd16(actor_owner + self) >= STEPS) {
            wr16(actor_owner + self, 0);
        }
    }
    return false;
}

/*
 * @routine C2:986D EffectColourRunUpdate
 * WHAT IT DOES: Runs the state of the actor that makes two rows of colours run beside the flying boss.
 * HOW: The state number ($94) picks the routine: start or run.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: false, the actor stays.
 */
bool EffectColourRunUpdate(u16 self)
{
    return EffectColourRunStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:9879 EffectColourRunStart
 * WHAT IT DOES: State 0: sets the actor up at a fixed place and starts the run.
 * HOW: Place $128, $190, animation $172; then runs the next state at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EffectColourRunStart(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_map_x + self, 0x0128);
    wr16(actor_map_y + self, 0x0190);
    inc16(actor_state + self);
    wr16(actor_in_use + self, 1);
    ActorSetAnimation(0x0172, self);
    wr16(actor_owner + self, 0);
    wr16(actor_screen_y + self, 0);
    return EffectColourRunGo();
}

/*
 * @routine C2:989C EffectColourRunGo
 * WHAT IT DOES: State 1: moves the colours on by one every frame.
 * HOW: Calls the turn and stays for good.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EffectColourRunGo(void)
{
    EffectColourRunTurn();
    return false;
}

/*
 * @routine C2:98A1 EffectColourRunTurn
 * WHAT IT DOES: Turns two groups of four colours in the palette buffer by one place each.
 * HOW: The last colour of a group is kept aside, the other three move up one, the last becomes the first.
 * The groups are colours 12 to 15 of two neighbouring sets.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectColourRunTurn(void)
{
    wr16(actor_scratch_1, rd16(run_colours + 6));
    wr16(run_colours + 6, rd16(run_colours + 4));
    wr16(run_colours + 4, rd16(run_colours + 2));
    wr16(run_colours + 2, rd16(run_colours));
    wr16(run_colours, rd16(actor_scratch_1));

    wr16(actor_scratch_1, rd16(shine_colour_4));
    wr16(shine_colour_4, rd16(shine_colour_3));
    wr16(shine_colour_3, rd16(shine_colour_2));
    wr16(shine_colour_2, rd16(shine_colour_1));
    wr16(shine_colour_1, rd16(actor_scratch_1));
}
