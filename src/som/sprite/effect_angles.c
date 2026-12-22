/* Spell effects: sines and cosines. A full turn is 256 steps.
 *
 * The table at DC:FEA8 has a quarter turn, 65 words, with 256 for 1. A sine from it is the
 * amount in the low byte and in the high byte $FF if it is below 0, 1 for exactly 1, else 0.
 * Exactly -1 is $FF00: an amount of 0 with the sign, so every user looks at that by itself.
 */
#include "som.h"

enum { QUARTER = 0x40, HALF = 0x80, NEGATIVE = 0x80 };

static u16 multiply(u8 one, u8 other)
{
    wr16(WRMPYA, W(other, one));                /* the second byte starts it */
    return rd16(RDMPYL);
}

/* A sine times an amount of 0 to 255, as a signed word with 256 for 1. */
static u16 times_byte(u16 sine, u8 amount)
{
    u16 product;

    if (LO(sine) != 0) {
        product = multiply(LO(sine), amount);
        return (HI(sine) & NEGATIVE) != 0 ? (u16)-product : product;
    }
    if ((HI(sine) & NEGATIVE) != 0) {
        return W(-amount, 0);
    }
    return HI(sine) != 0 ? W(amount, 0) : 0;
}

static u16 size_of(u16 amount)
{
    return (amount & 0x8000) != 0 ? (u16)-amount : amount;
}

/* A sine times a signed word; `size` is the word without its sign. */
static u16 times_word(u16 sine, u16 amount, u16 size)
{
    u8 minus = (amount & 0x8000) != 0 ? 0xFF : 0;
    u16 product, whole;

    if (LO(sine) == 0) {
        if ((HI(sine) & NEGATIVE) != 0) {
            return (u16)-size;
        }
        return HI(sine) != 0 ? size : 0;
    }
    minus ^= HI(sine);
    product = multiply(LO(sine), LO(size));
    if (minus != 0) {
        product = (u16)-product;
    }
    whole = W((product & 0x8000) != 0 ? 0xFF : 0, HI(product));
    if (HI(size) != 0) {
        product = multiply(HI(size), LO(sine));
        if (minus != 0) {
            product = (u16)-product;
        }
        whole = (u16)(product + whole);
    }
    return whole;
}

/*
 * @routine C1:48D9 EffectSineOf
 * WHAT IT DOES: Looks up an angle's sine.
 * HOW: The table has a quarter turn: angles in the second quarter count back from half a turn,
 * and those in the second half are the same with the sign.
 * WAITS: no.
 * Entry: the angle in A's low byte; X, not used. Exit: the sine, as described above, and in X
 * the offset in the table.
 */
struct r_a16_x16 EffectSineOf(u16 angle, u16 given)
{
    struct r_a16_x16 found;
    u16 step = LO(angle);
    bool minus = false;

    (void)given;
    if ((step & HALF) != 0) {
        step -= HALF;
        minus = step != 0;
    }
    if ((step & QUARTER) != 0) {
        step = (u16)(HALF - step);
    }
    found.x = (u16)(step << 1);
    found.a = rd16(sine_quarter + found.x);
    if (minus) {
        found.a |= 0xFF00;
    }
    return found;
}

/*
 * @routine C1:4923 EffectCosineOf
 * WHAT IT DOES: Looks up an angle's cosine.
 * HOW: The sine a quarter turn on.
 * WAITS: no.
 * Entry: the angle in A's low byte; X, not used. Exit: the cosine, in the form of a sine.
 */
u16 EffectCosineOf(u16 angle, u16 given)
{
    return EffectSineOf(W(HI(angle), LO(angle) + QUARTER), given).a;
}

/*
 * @routine C1:493A EffectSineTimes
 * WHAT IT DOES: Multiplies an amount of 0 to 255 by an angle's sine.
 * HOW: The hardware multiplies the sine's low byte; the sign is put on afterwards. A sine of
 * exactly 1 or -1 is not multiplied.
 * WAITS: no.
 * Entry: the angle in A's low byte and the amount in the high one; X, not used. Exit: the
 * signed product with 256 for 1, and X as the look-up leaves it.
 */
struct r_a16_x16 EffectSineTimes(u16 angle_and_amount, u16 given)
{
    struct r_a16_x16 result = EffectSineOf(angle_and_amount, given);

    result.a = times_byte(result.a, HI(angle_and_amount));
    return result;
}

/*
 * @routine C1:4993 EffectCosineTimes
 * WHAT IT DOES: Multiplies an amount of 0 to 255 by an angle's cosine.
 * HOW: As EffectSineTimes.
 * WAITS: no.
 * Entry: the angle in A's low byte and the amount in the high one; X, not used. Exit: the
 * signed product with 256 for 1.
 */
u16 EffectCosineTimes(u16 angle_and_amount, u16 given)
{
    return times_byte(EffectCosineOf(angle_and_amount, given), HI(angle_and_amount));
}

/*
 * @routine C1:49EC EffectSineTimesLong
 * WHAT IT DOES: Multiplies a signed 16-bit amount by an angle's sine.
 * HOW: Two hardware multiplications, for the amount's low and high byte, each given the sign
 * by itself. Original bugs: at a sine of exactly 1 or -1 the amount's own sign is lost, and a
 * product of the low byte of $8000 or more counts as below 0, which makes the result 256 too
 * small (or, with a minus, 256 too large).
 * WAITS: no.
 * Entry: the angle in A's low byte, the amount. Exit: the product, whole numbers only. The
 * original leaves the fraction in A, which nobody uses.
 */
u16 EffectSineTimesLong(u16 angle, u16 amount)
{
    u16 size = size_of(amount);
    struct r_a16_x16 sine = EffectSineOf(W(HI(size), LO(angle)), amount);

    return times_word(sine.a, amount, size);
}

/*
 * @routine C1:4AA8 EffectCosineTimesLong
 * WHAT IT DOES: Multiplies a signed 16-bit amount by an angle's cosine.
 * HOW: As EffectSineTimesLong, with the same bugs.
 * WAITS: no.
 * Entry: the angle in A's low byte, the amount. Exit: the product, whole numbers only.
 */
u16 EffectCosineTimesLong(u16 angle, u16 amount)
{
    u16 size = size_of(amount);
    u16 cosine = EffectCosineOf(W(HI(size), LO(angle)), amount);

    return times_word(cosine, amount, size);
}
