/* Division and square root for the actors. The number to divide is at $0246, what it is divided by at
 * $024E; the answer goes to $0256, what is left over to $025E. $02C5 is a word that is always 0.
 * The routines with a sign leave their numbers without one; what is left over has the sign of the
 * number that was divided.
 */
#include "som.h"

/* 0 less a word, with the borrow of the word below. */
static void negate_word(u32 place, bool *carry)
{
    u16 zero = rd16(word_zero);
    u16 word = rd16(place);

    wr16(place, sub16(zero, word, carry));
}

/* 0 less a number of one, two or four bytes. */
static void negate_8(u32 place)
{
    u8 zero = rd8(word_zero);

    wr8(place, (u8)(zero - rd8(place)));
}

static void negate_16(u32 place)
{
    bool carry = true;

    negate_word(place, &carry);
}

static void negate_32(u32 low, u32 high)
{
    bool carry = true;

    negate_word(low, &carry);
    negate_word(high, &carry);
}

/* A word one bit to the left; the carry comes in below and what falls out goes on. */
static bool shift_left(u32 place, bool carry)
{
    u16 word = rd16(place);

    wr16(place, (u16)(word << 1 | carry));
    return word >> 15;
}

/* One word in memory less another. */
static u16 less_word(u32 from, u32 what, bool *carry)
{
    u16 word = rd16(from);
    u16 less = rd16(what);

    return sub16(word, less, carry);
}

/*
 * @routine C2:2C91 ActorDivideBytes
 * WHAT IT DOES: Divides a byte by a byte, without sign.
 * HOW: The processor's own divider. Dividing by 0 leaves answer and rest as they were.
 * WAITS: no.
 * Entry: nothing in registers. Exit: true when the division was made, false for a division by 0.
 */
bool ActorDivideBytes(void)
{
    u8 by;

    wr8(WRDIVL, rd8(multiply_a));
    wr8(WRDIVH, 0x00);
    by = rd8(multiply_b);
    if (by == 0) {
        return false;
    }
    wr8(WRDIVB, by);
    wr8(product_low, rd8(RDDIVL));
    wr8(remainder, rd8(RDMPYL));
    return rd8(word_zero) == 0;
}

/*
 * @routine C2:2CBF ActorDivideWords
 * WHAT IT DOES: Divides a word by a word, without sign.
 * HOW: Bit by bit; the number at $0246 is used up. Dividing by 0 leaves answer and rest as they were.
 * A bit that falls out of the running rest is lost, so a number of $8000 or more to divide by can give
 * a wrong answer.
 * WAITS: no.
 * Entry: index, X as it came. Exit: z, true when the division was made, false for a division by 0; x, 0
 * or, after a division by 0, X as it came.
 */
struct r_x16_z ActorDivideWords(u8 index)
{
    u16 rest;

    if (rd16(multiply_b) == 0) {
        return (struct r_x16_z){ index, false };
    }
    wr16(product_low, 0);
    rest = rd16(word_zero);
    for (u8 bits = 16; bits != 0; bits--) {
        bool bit;

        (void)shift_left(product_low, false);
        bit = shift_left(multiply_a, false);
        rest = (u16)(rest << 1 | bit);
        if (rest >= rd16(multiply_b)) {
            rest = (u16)(rest - rd16(multiply_b));
            inc16(product_low);
        }
    }
    wr16(remainder, rest);
    return (struct r_x16_z){ 0, rd16(word_zero) == 0 };
}

/*
 * @routine C2:2CE6 ActorDivideLongs
 * WHAT IT DOES: Divides a number of 32 bits by another, without sign.
 * HOW: Bit by bit; the number at $0246 is used up. Dividing by 0 leaves answer and rest as they were.
 * WAITS: no.
 * Entry: nothing in registers. Exit: true when the division was made, false for a division by 0.
 */
bool ActorDivideLongs(void)
{
    u16 by = rd16(multiply_b);

    by |= rd16(multiply_b_high);
    if (by == 0) {
        return false;
    }
    wr16(product_low, 0);
    wr16(product_word_1, 0);
    wr16(remainder, 0);
    wr16(remainder_high, 0);
    for (u8 bits = 32; bits != 0; bits--) {
        bool carry = shift_left(product_low, false);

        (void)shift_left(product_word_1, carry);
        carry = shift_left(multiply_a, false);
        carry = shift_left(multiply_a_high, carry);
        carry = shift_left(remainder, carry);
        (void)shift_left(remainder_high, carry);

        carry = true;
        (void)less_word(remainder, multiply_b, &carry);
        (void)less_word(remainder_high, multiply_b_high, &carry);
        if (carry) {
            wr16(remainder, less_word(remainder, multiply_b, &carry));
            wr16(remainder_high, less_word(remainder_high, multiply_b_high, &carry));
            if (inc16(product_low) == 0) {
                inc16(product_word_1);
            }
        }
    }
    return rd16(word_zero) == 0;
}

/*
 * @routine C2:2D2E ActorDivideSignedBytes
 * WHAT IT DOES: Divides a byte by a byte, with sign; nothing calls it.
 * HOW: Takes the signs off, divides, and puts the signs of answer and rest right.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorDivideSignedBytes(void)
{
    u8 divided = rd8(multiply_a);
    u8 signs = divided ^ rd8(multiply_b);

    if (rd8(multiply_a) & 0x80) {
        negate_8(multiply_a);
    }
    if (rd8(multiply_b) & 0x80) {
        negate_8(multiply_b);
    }
    if (!ActorDivideBytes()) {
        return;
    }
    if (signs & 0x80) {
        negate_8(product_low);
    }
    if (divided & 0x80) {
        negate_8(remainder);
    }
}

/*
 * @routine C2:2D69 ActorDivideSignedWords
 * WHAT IT DOES: Divides a word by a word, with sign.
 * HOW: Takes the signs off, divides, and puts the signs of answer and rest right. After a division by 0
 * answer and rest are what they were before.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorDivideSignedWords(void)
{
    u16 divided = rd16(multiply_a);
    u16 signs = divided ^ rd16(multiply_b);

    if (rd16(multiply_a) & 0x8000) {
        negate_16(multiply_a);
    }
    if (rd16(multiply_b) & 0x8000) {
        negate_16(multiply_b);
    }
    if (!ActorDivideWords(0).z) {
        return;
    }
    if (signs & 0x8000) {
        negate_16(product_low);
    }
    if (divided & 0x8000) {
        negate_16(remainder);
    }
}

/*
 * @routine C2:2DA5 ActorDivideSignedLongs
 * WHAT IT DOES: Divides a number of 32 bits by another, with sign.
 * HOW: As ActorDivideSignedWords, with twice the words.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorDivideSignedLongs(void)
{
    u16 divided = rd16(multiply_a_high);
    u16 signs = divided ^ rd16(multiply_b_high);

    if (rd16(multiply_a_high) & 0x8000) {
        negate_32(multiply_a, multiply_a_high);
    }
    if (rd16(multiply_b_high) & 0x8000) {
        negate_32(multiply_b, multiply_b_high);
    }
    if (!ActorDivideLongs()) {
        return;
    }
    if (signs & 0x8000) {
        negate_32(product_low, product_word_1);
    }
    if (divided & 0x8000) {
        negate_32(remainder, remainder_high);
    }
}

/*
 * @routine C2:2DF9 ActorSquareRoot
 * WHAT IT DOES: Square root of a number of 32 bits, rounded down.
 * HOW: Digit by digit, two bits of the number for one of the root. The number at $0246 is used up while
 * the rest grows above it in $024A; the root comes out in $024E. Each step tries the root so far with a
 * bit pair 01 behind it, $4000 one word lower.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorSquareRoot(void)
{
    enum { TRIAL = 0x4000 };

    wr16(multiply_b, 0);
    wr16(body_half_width, 0);
    for (u8 bits = 16; bits != 0; bits--) {
        bool fits = rd16(multiply_a_high) >= TRIAL;
        u16 rest = less_word(body_half_width, multiply_b, &fits);

        if (fits) {
            wr16(body_half_width, rest);
            wr16(multiply_a_high, (u16)(rd16(multiply_a_high) - TRIAL));
        }
        (void)shift_left(multiply_b, fits);
        for (u8 twice = 0; twice < 2; twice++) {
            bool carry = shift_left(multiply_a, false);

            carry = shift_left(multiply_a_high, carry);
            (void)shift_left(body_half_width, carry);
        }
    }
}
