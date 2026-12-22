/* Spell effects: doors to two of the kinds of effect whose routines lie in bank D3.
 *
 * Each kind has a routine that opens it, one that works a step for a moving part, and one that
 * closes it. */
#include "som.h"

/*
 * @routine C1:4801 EffectDoorKind6Open
 * WHAT IT DOES: Door to the opening of the effect of kind 6.
 * HOW: A far call.
 * WAITS: as the opening does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectDoorKind6Open(u16 effect)
{
    EffectKind6OpenFar(effect);
}

/*
 * @routine C1:4806 EffectDoorKind6Close
 * WHAT IT DOES: Door to the closing of the effect of kind 6; nothing calls it.
 * HOW: A far call.
 * WAITS: as the closing does.
 * Entry: the part's record. Exit: nothing.
 */
void EffectDoorKind6Close(u16 part)
{
    EffectSparkCloseFar(part);
}

/*
 * @routine C1:480B EffectDoorKind6Step
 * WHAT IT DOES: Door to one step of a part of the effect of kind 6.
 * HOW: A far call. The effect's opening keeps this door's address, and the main loop jumps
 * through it.
 * WAITS: as the step does.
 * Entry: the part's record. Exit: what the step hands back.
 */
u16 EffectDoorKind6Step(u16 part)
{
    return EffectSparkStepFar(part);
}

/*
 * @routine C1:4810 EffectDoorSpareOpen
 * WHAT IT DOES: Door to the opening of an effect that has no number; nothing calls it.
 * HOW: A far call.
 * WAITS: as the opening does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectDoorSpareOpen(u16 effect)
{
    EffectGustOpenFar(effect);
}

/*
 * @routine C1:4815 EffectDoorSpareClose
 * WHAT IT DOES: Door to the closing of that effect; nothing calls it.
 * HOW: A far call.
 * WAITS: as the closing does.
 * Entry: the part's record. Exit: nothing.
 */
void EffectDoorSpareClose(u16 part)
{
    EffectGustCloseFar(part);
}

/*
 * @routine C1:481A EffectDoorSpareStep
 * WHAT IT DOES: Door to one step of a part of that effect.
 * HOW: A far call. The effect's opening keeps this door's address, and the main loop jumps
 * through it.
 * WAITS: as the step does.
 * Entry: the part's record. Exit: what the step hands back.
 */
u16 EffectDoorSpareStep(u16 part)
{
    return EffectGustStepFar(part);
}
