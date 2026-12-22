/* An actor that only lets a colour pulse; the Japanese version has it at another place. */
#include "som.h"

#if !JP
enum { FADE_STEPS = 3, ONE_COLOUR = 0x8F0D };

/* True in the sixth frame of the running state. */
static bool sixth_frame(void)
{
    u16 self = rd16(actor_now);

    return rd16(picture_part_to_or_heading + self) == 6;
}

/*
 * @routine C2:D3F9 EnemyPulseOtherUpdate
 * WHAT IT DOES: Runs another actor with a pulsing colour, for other palettes.
 * HOW: Its state picks one of three routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the actor is to go, here never.
 */
bool EnemyPulseOtherUpdate(u16 self)
{
    return EnemyPulseOtherStateTable((u16)(rd16(flight_mist_to + self) << 1));
}

/*
 * @routine C2:D407 EnemyPulseOtherStart
 * WHAT IT DOES: First frame of that actor.
 * HOW: Next state, frame count 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyPulseOtherStart(void)
{
    u16 self = rd16(actor_now);

    (void)inc16(flight_mist_to + self);
    wr16(picture_part_to_or_heading + self, 0);
    return false;
}

/*
 * @routine C2:D411 EnemyPulseOtherForth
 * WHAT IT DOES: Sends the pulsing colour one way.
 * HOW: Six frames after the last change a fade of three steps starts for colour 15 of row 13, towards
 * palette $19; then comes the state for the way back.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyPulseOtherForth(void)
{
    if (sixth_frame()) {
        (void)EffectFadeStart(FADE_STEPS, 0x0019, ONE_COLOUR);
        u16 self = rd16(actor_now);
        (void)inc16(flight_mist_to + self);
        wr16(picture_part_to_or_heading + self, 0);
    }
    return false;
}

/*
 * @routine C2:D431 EnemyPulseOtherBack
 * WHAT IT DOES: Sends the pulsing colour the other way.
 * HOW: As the way forth, towards palette $16, and back to the state before.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyPulseOtherBack(void)
{
    if (sixth_frame()) {
        (void)EffectFadeStart(FADE_STEPS, 0x0016, ONE_COLOUR);
        u16 self = rd16(actor_now);
        (void)dec16(flight_mist_to + self);
        wr16(picture_part_to_or_heading + self, 0);
    }
    return false;
}
#endif
