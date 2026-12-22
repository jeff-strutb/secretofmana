/* Sine and cosine. A full turn is 1024, and the result is in 1/256: 256 is one. */
#include "som.h"

enum {
    QUARTER_TURN = 0x0100, HALF_TURN = 0x0200, TURN_MASK = 0x03FF,
    FIRST_ONE = 0xF6    /* from here to the quarter turn the sine is rounded to one */
};

/*
 * @routine C2:2A59 ActorCosine
 * WHAT IT DOES: Cosine of an angle.
 * HOW: The sine a quarter turn further on; adds 1 to the angle's high byte.
 * WAITS: no.
 * Entry: angle, 1024 to a turn. Exit: a, the cosine, 256 for one; x, the place in the table it was read at.
 */
struct r_a16_x16 ActorCosine(u16 angle)
{
    return ActorSine((u16)(angle + QUARTER_TURN));
}

/*
 * @routine C2:2A60 ActorSine
 * WHAT IT DOES: Sine of an angle.
 * HOW: Takes full turns off, then goes by halves and quarters.
 * WAITS: no.
 * Entry: angle, 1024 to a turn. Exit: a, the sine, 256 for one; x, the place in the table it was read at.
 */
struct r_a16_x16 ActorSine(u16 angle)
{
    return ActorSineTurn(angle & TURN_MASK);
}

/*
 * @routine C2:2A67 ActorSineTurn
 * WHAT IT DOES: Sine within one turn.
 * HOW: The second half of the turn is the first with the other sign.
 * WAITS: no.
 * Entry: angle, 0 to 1023. Exit: a, the sine; x, the place in the table.
 */
struct r_a16_x16 ActorSineTurn(u16 angle)
{
    struct r_a16_x16 sine;

    if (angle < HALF_TURN) {
        return ActorSineHalf(angle);
    }
    sine = ActorSineHalf(angle & (HALF_TURN - 1));
    sine.a = (u16)-sine.a;
    return sine;
}

/*
 * @routine C2:2A7B ActorSineHalf
 * WHAT IT DOES: Sine within half a turn.
 * HOW: The second quarter is the first read backwards.
 * WAITS: no.
 * Entry: angle, 0 to 511. Exit: a, the sine; x, the place in the table.
 */
struct r_a16_x16 ActorSineHalf(u16 angle)
{
    if (angle < 0x00FF) {
        return ActorSineQuarter(angle);
    }
    wr16(actor_count_scratch, angle);
    return ActorSineQuarter((u16)(HALF_TURN - rd16(actor_count_scratch)));
}

/*
 * @routine C2:2A92 ActorSineQuarter
 * WHAT IT DOES: Sine within a quarter turn.
 * HOW: A table of bytes; from 246 on, where the byte would round to 256, the answer is one.
 * WAITS: no.
 * Entry: angle, 0 to 257. Exit: a, the sine; x, the angle.
 */
struct r_a16_x16 ActorSineQuarter(u16 angle)
{
    if (angle >= FIRST_ONE) {
        return (struct r_a16_x16){ 0x0100, angle };
    }
    return (struct r_a16_x16){ rd16(sine_table + angle) & 0x00FF, angle };
}
