/* Spell effects: sines and cosines. A full turn is 256 steps. */
#include "sprite/effect_angles.h"

#include "data/data.h"

enum { QUARTER = 0x40, HALF = 0x80 };

/*
 * @routine C1:48D9 EffectSineOf
 * WHAT IT DOES: Looks up an angle's sine, -256 to 256.
 * HOW: The table has a quarter turn: angles in the second quarter count back from half a turn, and those in the second
 * half are the same with the sign.
 */
static int sine_of(u8 angle)
{
    int step = angle % HALF;
    int sine;

    if (step > QUARTER) {
        step = HALF - step;
    }
    sine = data.sine_quarter[step];
    return angle >= HALF ? -sine : sine;
}

/*
 * @routine C1:4923 EffectCosineOf
 * WHAT IT DOES: Looks up an angle's cosine: the sine a quarter turn on.
 */
static int cosine_of(u8 angle)
{
    return sine_of((u8)(angle + QUARTER));
}

/*
 * @routine C1:493A EffectSineTimes
 * WHAT IT DOES: Multiplies an amount by an angle's sine; the result is in 256ths.
 */
int EffectSineTimes(u8 angle, int amount)
{
    return sine_of(angle) * amount;
}

/*
 * @routine C1:4993 EffectCosineTimes
 * WHAT IT DOES: Multiplies an amount by an angle's cosine; the result is in 256ths.
 */
int EffectCosineTimes(u8 angle, int amount)
{
    return cosine_of(angle) * amount;
}

/*
 * @routine C1:49EC EffectSineTimesLong
 * WHAT IT DOES: Multiplies an amount by an angle's sine; the result is in whole numbers, rounded down.
 */
int EffectSineTimesLong(u8 angle, int amount)
{
    return (sine_of(angle) * amount) >> 8;
}

/*
 * @routine C1:4AA8 EffectCosineTimesLong
 * WHAT IT DOES: Multiplies an amount by an angle's cosine; the result is in whole numbers, rounded down.
 */
int EffectCosineTimesLong(u8 angle, int amount)
{
    return (cosine_of(angle) * amount) >> 8;
}
