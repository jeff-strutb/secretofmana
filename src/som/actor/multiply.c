/* Multiplication for the actors. The numbers are at $0246 and $024E, low byte first, the product at
 * $0256. $02C5 is a word that is always 0. The routines with a sign leave their numbers without one.
 */
#include "som.h"

/* 0 less a word, with the borrow of the word below. */
static void negate_word(u32 place, bool *carry)
{
    u16 zero = rd16(word_zero);
    u16 word = rd16(place);

    wr16(place, sub16(zero, word, carry));
}

/* 0 less a byte. */
static void negate_byte(u32 place)
{
    u8 zero = rd8(word_zero);

    wr8(place, (u8)(zero - rd8(place)));
}

/* Adds one word in memory to another. */
static void add_word(u32 to, u32 what, bool *carry)
{
    u16 sum = rd16(to);
    u16 more = rd16(what);

    wr16(to, add16(sum, more, carry));
}

/* Adds a register's byte to one of the product's. */
static void add_register(u32 to, u32 register_place, bool *carry)
{
    u8 more = rd8(register_place);
    u8 sum = rd8(to);

    wr8(to, add8(more, sum, carry));
}

/* A word one bit to the left; the carry comes in below and what falls out goes on. */
static bool shift_left(u32 place, bool carry)
{
    u16 word = rd16(place);

    wr16(place, (u16)(word << 1 | carry));
    return word >> 15;
}

/*
 * @routine C2:2AA6 ActorMultiplyBytes
 * WHAT IT DOES: Multiplies two bytes without sign.
 * HOW: The processor's own multiplier: $0246 times $024E, product at $0256 and $0257.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorMultiplyBytes(void)
{
    wr8(WRMPYA, rd8(multiply_a));
    wr8(WRMPYB, rd8(multiply_b));
    wr8(product_low, rd8(RDMPYL));
    wr8(product_low + 1, rd8(RDMPYH));
}

/*
 * @routine C2:2AC3 ActorMultiplyWords
 * WHAT IT DOES: Multiplies two words without sign, to 32 bits.
 * HOW: Four products of bytes, added at their places. The first number of the next product is already
 * written while the running one is worked out, which the multiplier allows. A carry out of the third
 * byte in the middle two sums is lost, so the product of two very large numbers can be $1000000 short.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorMultiplyWords(void)
{
    bool carry;
    u16 high, sum;

    wr8(product_word_1, 0);
    wr8(product_word_1 + 1, 0);
    wr8(WRMPYA, rd8(multiply_a));
    wr8(WRMPYB, rd8(multiply_b));     /* low times low */
    wr8(WRMPYA, rd8(multiply_a + 1));
    wr8(product_low, rd8(RDMPYL));
    wr8(product_low + 1, rd8(RDMPYH));

    wr8(WRMPYB, rd8(multiply_b));     /* high times low */
    wr8(WRMPYA, rd8(multiply_a));
    carry = false;
    add_register(product_low + 1, RDMPYL, &carry);
    add_register(product_word_1, RDMPYH, &carry);

    wr8(WRMPYB, rd8(multiply_b + 1));     /* low times high */
    wr8(WRMPYA, rd8(multiply_a + 1));
    carry = false;
    add_register(product_low + 1, RDMPYL, &carry);
    add_register(product_word_1, RDMPYH, &carry);

    wr8(WRMPYB, rd8(multiply_b + 1));     /* high times high */
    high = rd16(RDMPYL);
    sum = rd16(product_word_1);
    wr16(product_word_1, (u16)(high + sum));
}

/*
 * @routine C2:2B2F ActorMultiplyLongs
 * WHAT IT DOES: Multiplies two numbers of 32 bits without sign, to 64 bits.
 * HOW: Bit by bit, from the top of the number at $024E, which is used up. The product is at $0256 to $025D.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorMultiplyLongs(void)
{
    wr16(product_low, 0);
    wr16(product_word_1, 0);
    wr16(product_word_2, 0);
    wr16(product_word_3, 0);
    for (u8 bits = 32; bits != 0; bits--) {
        bool carry = shift_left(product_low, false);

        carry = shift_left(product_word_1, carry);
        carry = shift_left(product_word_2, carry);
        (void)shift_left(product_word_3, carry);
        carry = shift_left(multiply_b, false);
        carry = shift_left(multiply_b_high, carry);
        if (carry) {
            carry = false;
            add_word(product_low, multiply_a, &carry);
            add_word(product_word_1, multiply_a_high, &carry);
            add_word(product_word_2, word_zero, &carry);
            add_word(product_word_3, word_zero, &carry);
        }
    }
}

/*
 * @routine C2:2B68 ActorMultiplySignedBytes
 * WHAT IT DOES: Multiplies two bytes with sign; nothing calls it.
 * HOW: Takes the signs off, multiplies, and should turn the product round. That end was put together for
 * a 16-bit A but runs with 8 bits, so the processor reads other instructions there: it changes A alone,
 * and a negative product stays positive in $0256.
 * WAITS: no.
 * Entry: index, X as it came, used by the wrong instruction. Exit: nothing.
 */
void ActorMultiplySignedBytes(u16 index)
{
    u8 signs = rd8(multiply_a);

    signs ^= rd8(multiply_b);
    if (rd8(multiply_a) & 0x80) {
        negate_byte(multiply_a);
    }
    if (rd8(multiply_b) & 0x80) {
        negate_byte(multiply_b);
    }
    ActorMultiplyBytes();
    if (signs & 0x80) {
        (void)rd8(product_low);
        (void)rd8(wild_read_place + index);
    }
}

/*
 * @routine C2:2B94 ActorMultiplySignedWords
 * WHAT IT DOES: Multiplies two words with sign, to 32 bits.
 * HOW: Takes the signs off, multiplies, and turns the product round if just one was negative.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorMultiplySignedWords(void)
{
    bool carry;
    u16 signs = rd16(multiply_a);

    signs ^= rd16(multiply_b);
    if (rd16(multiply_a) & 0x8000) {
        carry = true;
        negate_word(multiply_a, &carry);
    }
    if (rd16(multiply_b) & 0x8000) {
        carry = true;
        negate_word(multiply_b, &carry);
    }
    ActorMultiplyWords();
    if (signs & 0x8000) {
        carry = true;
        negate_word(product_low, &carry);
        negate_word(product_word_1, &carry);
    }
}

/*
 * @routine C2:2BC3 ActorMultiplySignedLongs
 * WHAT IT DOES: Multiplies two numbers of 32 bits with sign, to 64 bits.
 * HOW: As ActorMultiplySignedWords, with twice the words. Of two numbers with 16 bits of fraction the
 * product's middle two words, from $0258, are the result.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorMultiplySignedLongs(void)
{
    bool carry;
    u16 signs = rd16(multiply_a_high);

    signs ^= rd16(multiply_b_high);
    if (rd16(multiply_a_high) & 0x8000) {
        carry = true;
        negate_word(multiply_a, &carry);
        negate_word(multiply_a_high, &carry);
    }
    if (rd16(multiply_b_high) & 0x8000) {
        carry = true;
        negate_word(multiply_b, &carry);
        negate_word(multiply_b_high, &carry);
    }
    ActorMultiplyLongs();
    if (signs & 0x8000) {
        carry = true;
        negate_word(product_low, &carry);
        negate_word(product_word_1, &carry);
        negate_word(product_word_2, &carry);
        negate_word(product_word_3, &carry);
    }
}

/*
 * @routine C2:2C0A ActorMatrixMultiplyBytes
 * WHAT IT DOES: Multiplies two bytes with sign, with the picture processor; nothing calls it.
 * HOW: Mode 7's multiplier: the first number, stretched to 16 bits, goes to the matrix place A, the
 * second to B. It would spoil a mode 7 picture being shown.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorMatrixMultiplyBytes(void)
{
    u8 number = rd8(multiply_a);
    u8 high;

    wr8(M7A, number);
    high = rd8(word_zero);
    if (number & 0x80) {
        high = 0xFF;
    }
    wr8(M7A, high);
    wr8(M7B, rd8(multiply_b));
    wr8(product_low, rd8(MPYL));
    wr8(product_low + 1, rd8(MPYM));
}

/*
 * @routine C2:2C2F ActorMatrixMultiplyWords
 * WHAT IT DOES: Multiplies two words, to 32 bits, with the picture processor; nothing calls it.
 * HOW: The first number times the low byte of the second, then times its high byte, one place up.
 * Mode 7's multiplier takes both bytes as signed, so a second number whose low byte is $80 or more
 * gives a wrong product.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorMatrixMultiplyWords(void)
{
    bool carry = false;
    u8 top, zero;

    wr8(M7A, rd8(multiply_a));
    wr8(M7A, rd8(multiply_a + 1));
    wr8(M7B, rd8(multiply_b));
    wr8(product_low, rd8(MPYL));
    wr8(product_low + 1, rd8(MPYM));
    top = rd8(MPYH);
    wr8(product_word_1, top);
    wr8(product_word_1 + 1, 0);
    if (top & 0x80) {
        wr8(product_word_1 + 1, 0xFF);
    }

    wr8(M7A, rd8(multiply_a));
    wr8(M7A, rd8(multiply_a + 1));
    wr8(M7B, rd8(multiply_b + 1));
    zero = rd8(word_zero);
    wr8(product_low, add8(zero, rd8(product_low), &carry));
    add_register(product_low + 1, MPYL, &carry);
    add_register(product_word_1, MPYM, &carry);
    add_register(product_word_1 + 1, MPYH, &carry);
}
