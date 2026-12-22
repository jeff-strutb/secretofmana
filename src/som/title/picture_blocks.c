/* The blocks of the packed picture: reading 8 by 8 numbers, scaling them, turning them into dots. */
#include "som.h"

/* A block is 8 lines of 8 words at the start of the direct page it is given; the work space is on 128. */
enum { BLOCK_FIRST = 0, WORK = 128, LINE_BYTES = 16, BLOCK_BYTES = 128, SIDE = 8 };

/* Where the numbers after the first one go in a block: along its diagonals, to and fro. */
static const u8 diagonal_order[63] = {
    2, 16, 32, 18, 4, 6, 20, 34, 48, 64, 50, 36, 22, 8, 10, 24,
    38, 52, 66, 80, 96, 82, 68, 54, 40, 26, 12, 14, 28, 42, 56, 70,
    84, 98, 112, 114, 100, 86, 72, 58, 44, 30, 46, 60, 74, 88, 102, 116,
    118, 104, 90, 76, 62, 78, 92, 106, 120, 122, 108, 94, 110, 124, 126
};

/*
 * @routine E0:995C TitleBlockRead
 * WHAT IT DOES: Reads the 64 numbers of a block out of the packed picture.
 * HOW: The first is the difference to the block before. The others go along the diagonals. This is the
 * routine as it runs with an 8-bit A, which the program never does: only the low byte of each word is
 * written. The other width, the one in use, stores whole words. The original has the 64 calls written out
 * one by one.
 * WAITS: no.
 * Entry: the first number of the block before, the place in bank 7F of the reader of the packed bits, the
 * direct page with the block. Exit: the first number.
 */
u16 TitleBlockRead(u8 before, u16 reader, u16 dp)
{
    u16 value;
    int i;

    wr8(DP(dp, BLOCK_FIRST), before);
    value = TitleBitsReadNumber(reader);
    wr8(DP(dp, BLOCK_FIRST), (u8)(LO(value) + rd8(DP(dp, BLOCK_FIRST))));
    for (i = 0; i < 63; i++) {
        value = TitleBitsReadNumber(reader);
        wr8(DP(dp, diagonal_order[i]), LO(value));
    }
    return W(HI(value), rd8(DP(dp, BLOCK_FIRST)));
}

u16 TitleBlockRead_a16(u16 before, u16 reader, u16 dp)
{
    u16 value;
    int i;

    wr16(DP(dp, BLOCK_FIRST), before);
    value = TitleBitsReadNumber(reader);
    wr16(DP(dp, BLOCK_FIRST), (u16)(value + rd16(DP(dp, BLOCK_FIRST))));
    for (i = 0; i < 63; i++) {
        value = TitleBitsReadNumber(reader);
        wr16(DP(dp, diagonal_order[i]), value);
    }
    return rd16(DP(dp, BLOCK_FIRST));
}

/*
 * @routine E0:9AA4 TitleBlockScale
 * WHAT IT DOES: Multiplies each number of a block by its step.
 * HOW: The 64 steps lie at $1D00, a byte each, with a 0 after them that ends the loop. The screen's
 * multiplier does it: the step without a sign, times the number's low byte with one; that byte is written
 * twice, for the register takes the last. The low 16 bits of the product replace the number.
 * WAITS: no.
 * Entry: the direct page with the block. Exit: nothing.
 */
void TitleBlockScale(u16 dp)
{
    u16 step_at = 0x1D00, place = 0;

    for (;;) {
        u8 step = rd8(AT(0x00, step_at));
        u8 number;

        if (step == 0) {
            return;
        }
        step_at = (u16)(step_at + 1);
        wr8(M7A, step);
        wr8(M7A, 0);
        number = rd8(AT(0x00, dp + place));
        wr8(M7B, number);
        wr8(M7B, number);
        wr8(AT(0x00, dp + place), rd8(MPYL));
        place = (u16)(place + 1);
        wr8(AT(0x00, dp + place), rd8(MPYM));
        place = (u16)(place + 1);
    }
}

/* The eight patterns of the transform, from none to seven changes of sign: bit n is set where number n is
   taken away. */
static const u8 taken_away[SIDE] = { 0x00, 0xF0, 0x3C, 0xCC, 0x66, 0x96, 0x5A, 0xAA };

/* Adds up a column of eight words with the signs of a pattern, on top of a start value. */
static u16 sum_column(u16 column, u8 minus, u16 sum)
{
    int line;

    for (line = 0; line < SIDE; line++) {
        u16 number = rd16(DP(column, line * LINE_BYTES));

        sum = (u16)((minus >> line & 1) != 0 ? sum - number : sum + number);
    }
    return sum;
}

/* An eighth of a sum, with its sign. */
static u16 eighth(u16 sum)
{
    sum >>= 3;
    return (sum & 0x1000) != 0 ? sum | 0xF000 : sum;
}

/*
 * @routine E0:9AD4 TitleBlockTransform
 * WHAT IT DOES: Turns a block's 64 numbers into the values of its 8 by 8 dots.
 * HOW: A Walsh transform, which needs only sums and differences: each result is the sum of eight numbers,
 * each added or taken away as one of eight patterns says. The first pass goes from the block's columns to
 * lines of the work space at 128, the second from the columns there back to lines of the block, so that it
 * ends the right way round; the second one divides by 8 and rounds. The original has all sums written out.
 * WAITS: no.
 * Entry: the direct page with the block, a multiple of 256. Exit: nothing.
 */
void TitleBlockTransform(u16 dp)
{
    int column, i;

    for (column = 0; column < SIDE; column++) {
        for (i = 0; i < SIDE; i++) {
            u16 sum = sum_column((u16)(dp + column * 2), taken_away[i], 0);

            wr16(DP(dp, WORK + column * LINE_BYTES + i * 2), sum);
        }
    }
    for (column = 0; column < SIDE; column++) {
        for (i = 0; i < SIDE; i++) {
            u16 sum = sum_column((u16)(dp + WORK + column * 2), taken_away[i], 4);

            wr16(DP(dp, column * LINE_BYTES + i * 2), eighth(sum));
        }
    }
}
