/* The blocks of the packed picture: 8 by 8 numbers are read, scaled, and turned into the values of 8 by 8 dots. */
#include "title/picture_blocks.h"

#include "title/title_data.h"

enum { SIDE = 8 };

/* Where the numbers after the first one go in a block: along its diagonals, to and fro. */
static const u8 diagonal_order[BLOCK_DOTS - 1] = {
    1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48,
    41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15,
    23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};

/*
 * @routine E0:995C TitleBlockRead
 * WHAT IT DOES: Reads the 64 numbers of a block. The first is the difference to that of the block before.
 */
static void TitleBlockRead(s16 block[BLOCK_DOTS], int before, TitleBits *reader)
{
    block[0] = (s16)(before + TitleBitsReadNumber(reader));
    for (int i = 0; i < BLOCK_DOTS - 1; i++)
        block[diagonal_order[i]] = (s16)TitleBitsReadNumber(reader);
}

/*
 * @routine E0:9AA4 TitleBlockScale
 * WHAT IT DOES: Multiplies each number by its step.
 * HOW: Only the low eight bits of a number take part, with their sign. That matters for the first one alone, which adds up
 * from block to block; the others are never larger.
 */
static void TitleBlockScale(s16 block[BLOCK_DOTS])
{
    const u8 *steps = title_tables()->block_steps;

    for (int i = 0; i < BLOCK_DOTS; i++)
        block[i] = (s16)((s8)block[i] * steps[i]);
}

/* The eight patterns of the transform, from none to seven changes of sign: bit n is set where number n is taken away. */
static const u8 taken_away[SIDE] = { 0x00, 0xF0, 0x3C, 0xCC, 0x66, 0x96, 0x5A, 0xAA };

/* Adds up a column of eight numbers with the signs of a pattern, on top of a start value. A sum has 16 bits. */
static s16 sum_column(const s16 *column, u8 minus, int sum)
{
    for (int line = 0; line < SIDE; line++) {
        int number = column[line * SIDE];

        sum += (minus >> line & 1) != 0 ? -number : number;
    }
    return (s16)sum;
}

/*
 * @routine E0:9AD4 TitleBlockTransform
 * WHAT IT DOES: Turns a block's 64 numbers into the values of its dots.
 * HOW: A Walsh transform, which needs only sums and differences. Each pass goes from columns to lines, so that after two
 * the block is the right way round again; the second divides by 8 and rounds.
 */
static void TitleBlockTransform(s16 block[BLOCK_DOTS])
{
    s16 half_way[BLOCK_DOTS];

    for (int column = 0; column < SIDE; column++)
        for (int i = 0; i < SIDE; i++)
            half_way[column * SIDE + i] = sum_column(&block[column], taken_away[i], 0);
    for (int column = 0; column < SIDE; column++)
        for (int i = 0; i < SIDE; i++)
            block[column * SIDE + i] = sum_column(&half_way[column], taken_away[i], 4) >> 3;
}

/*
 * @routine E0:9D0E TitleBlockUnpack
 */
int TitleBlockUnpack(s16 block[BLOCK_DOTS], int before, TitleBits *reader)
{
    int first;

    TitleBlockRead(block, before, reader);
    first = block[0];
    TitleBlockScale(block);
    TitleBlockTransform(block);
    return first;
}
