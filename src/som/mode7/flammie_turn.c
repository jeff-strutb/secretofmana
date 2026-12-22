/* Turning and sizing Flammie's picture in the show of its coming. */
#include "som.h"

enum { TURN_STEPS = 0x48, QUARTER_TURN = 0x12 };

/* The matrix registers take the low byte, then the high one. */
static void write_twice(u32 reg, u16 value)
{
    wr8(reg, LO(value));
    wr8(reg, HI(value));
}

/*
 * @routine C6:44DB FlightFlammieSetMatrix
 * WHAT IT DOES: Sets the Mode 7 matrix for the picture's angle and size.
 * HOW: The sines at C6:46EA cover a turn in 72 steps of 5 degrees, $0100 being 1; the cosine is the sine a
 * quarter turn on. A and B are cosine and sine divided by the size across at $40, D and C the cosine
 * and the negative sine divided by the size down at $42. The angle is at $44.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieSetMatrix(void)
{
    u16 ahead = (u16)((rd16(flammie_angle) & 0xFF) + QUARTER_TURN);
    if (ahead >= TURN_STEPS) {
        ahead = (u16)(ahead - TURN_STEPS);
    }
    wr16(flammie_scratch_number, rd16(flammie_sines + ahead * 2u));
    struct r_a16_c part = FlightFlammieDivide(rd16(flammie_size_across), false);
    write_twice(M7A, part.a);
    part = FlightFlammieDivide(rd16(flammie_size_down), part.c);
    write_twice(M7D, part.a);

    u16 angle = rd16(flammie_angle) & 0xFF;
    wr16(flammie_scratch_number, rd16(flammie_sines + angle * 2u));
    part = FlightFlammieDivide(rd16(flammie_size_across), false);
    write_twice(M7B, part.a);
    wr16(flammie_scratch_number, (u16)-rd16(flammie_scratch_number));
    part = FlightFlammieDivide(rd16(flammie_size_down), part.c);
    write_twice(M7C, part.a);
}

/* Shifts a word up by a bit, the carry going in below; gives back the bit that falls out. */
static bool rotate_up(u32 place, bool carry)
{
    u16 word = rd16(place);

    wr16(place, (u16)(word << 1 | carry));
    return (word & 0x8000) != 0;
}

/*
 * @routine C6:4556 FlightFlammieDivide
 * WHAT IT DOES: Divides a sine by a size: 128 times the number at $30, by the size given.
 * HOW: Long division without the sign, 24 rounds: $36 and $34 shift the number out above and the
 * quotient in below, $38 has the rest, $32 the size. A quotient's bit goes in with the next round, so
 * the last one never does and stays in the carry. The carry on entry only shows in what is
 * left at $36. A positive result of $8000 or more becomes $7FFF.
 * WAITS: no.
 * Entry: the size; the carry. Exit: the result with its sign; the last bit of the quotient, or for a number
 * that is not negative whether the result was cut to $7FFF.
 */
struct r_a16_c FlightFlammieDivide(u16 size, bool c)
{
    wr16(flammie_scratch_factor, size);
    u16 number = rd16(flammie_scratch_number);
    if (number & 0x8000) {
        number = (u16)-number;
    }
    wr16(flammie_scratch_dividend, number);
    wr16(flammie_scratch_quotient, 0);
    wr16(flammie_scratch_rest, 0);

    for (int round = 0; round < 24; round++) {
        c = rotate_up(flammie_scratch_quotient, c);
        c = rotate_up(flammie_scratch_dividend, c);
        c = rotate_up(flammie_scratch_rest, c);
        u16 rest = rd16(flammie_scratch_rest);
        if (c || rest >= rd16(flammie_scratch_factor)) {
            wr16(flammie_scratch_rest, (u16)(rest - rd16(flammie_scratch_factor)));
            c = true;
        }
    }

    bool negative = (rd16(flammie_scratch_number) & 0x8000) != 0;
    u16 quotient = rd16(flammie_scratch_quotient);
    if (negative) {
        return (struct r_a16_c){ (u16)-quotient, c };
    }
    if (quotient >= 0x8000) {
        return (struct r_a16_c){ 0x7FFF, true };
    }
    return (struct r_a16_c){ quotient, false };
}

/*
 * @routine C6:45D3 FlightFlammieMultiply
 * WHAT IT DOES: Multiplies the word at $30 by the byte at $33.
 * HOW: Two products of the hardware's multiplier, the second put on top of the first a byte higher. The
 * result of three bytes takes the place of the word, $30 to $32.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieMultiply(void)
{
    wr8(WRMPYA, rd8(flammie_scratch_factor + 1));
    wr8(WRMPYB, rd8(flammie_scratch_number));
    u16 lower = rd16(RDMPYL);
    wr8(WRMPYB, rd8(flammie_scratch_number + 1));
    wr16(flammie_scratch_number, lower);

    bool carry = false;
    u8 middle = rd8(RDMPYL);
    wr8(flammie_scratch_number + 1, add8(middle, rd8(flammie_scratch_number + 1), &carry));
    wr8(flammie_scratch_factor, add8(rd8(RDMPYH), 0, &carry));
}
