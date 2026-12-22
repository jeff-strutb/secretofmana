/* Turning and sizing Flammie's picture in the show of its coming. */
#include "mode7/flammie_parts.h"

#include "data/data.h"
#include "video/video.h"

enum { TURN_STEPS = 72, QUARTER_TURN = 18 };

/*
 * @routine C6:4556 FlightFlammieDivide
 * WHAT IT DOES: Divides a sine by a size, 128 for 1. A result too large for the matrix is made the largest there is, but
 * only when it is not negative.
 */
static s16 divide(int sine, u16 size)
{
    int number = (sine < 0 ? -sine : sine) * 128 / size & 0xFFFF;

    if (sine < 0)
        return (s16)-number;
    return (s16)(number < 0x8000 ? number : 0x7FFF);
}

/*
 * @routine C6:44DB FlightFlammieSetMatrix
 * WHAT IT DOES: Sets the matrix for the picture's angle and size. The cosine is the sine a quarter turn on.
 */
void FlightFlammieSetMatrix(int angle, u16 size)
{
    int sine = data.flammie_sines[angle];
    int cosine = data.flammie_sines[(angle + QUARTER_TURN) % TURN_STEPS];

    picture.ground.a = divide(cosine, size);
    picture.ground.b = divide(sine, size);
    picture.ground.c = divide(-sine, size);
    picture.ground.d = divide(cosine, size);
}
