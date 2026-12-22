/* sine.c: sine and cosine for the big enemies. A full turn is 1024, and the result is in 1/256: 256 is one. */
#include "actor/actor_math.h"

#include "data/data.h"

enum {
    QUARTER_TURN = 256, HALF_TURN = 512, TURN_MASK = 1023,
    FIRST_ONE = 246             /* from here to the quarter turn the sine is rounded to one */
};

/*
 * @routine C2:2A7B ActorSineHalf
 * @routine C2:2A92 ActorSineQuarter
 * WHAT IT DOES: Sine within half a turn: a table of bytes for the first quarter, read backwards for the second.
 */
static int sine_half(int angle)
{
    int place = angle < QUARTER_TURN ? angle : HALF_TURN - angle;

    return place >= FIRST_ONE ? 256 : data.sine_table[place];
}

/*
 * @routine C2:2A60 ActorSine
 * @routine C2:2A67 ActorSineTurn
 * WHAT IT DOES: Sine of an angle. The second half of the turn is the first with the other sign.
 */
int ActorSine(int angle)
{
    int in_turn = angle & TURN_MASK;

    return in_turn < HALF_TURN ? sine_half(in_turn) : -sine_half(in_turn - HALF_TURN);
}

/*
 * @routine C2:2A59 ActorCosine
 * WHAT IT DOES: Cosine of an angle: the sine a quarter turn further on.
 */
int ActorCosine(int angle)
{
    return ActorSine(angle + QUARTER_TURN);
}
