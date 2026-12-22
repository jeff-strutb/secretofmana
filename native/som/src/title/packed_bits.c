/* Reading the packed picture: codes of different lengths, looked up in a tree bit by bit. */
#include "title/picture.h"

#include <assert.h>

enum { FORKS = COUNT(((TitleBits *)0)->fork) };

/* Where a branch leads: to a fork, or, past the last possible fork, to a value. */
static u16 branch(const u8 *values, int count, int to)
{
    if (to < FORKS)
        return (u16)to;
    assert(to - FORKS < count);
    (void)count;
    return TITLE_BITS_VALUE | values[to - FORKS];
}

/*
 * @routine E0:A090 TitleBitsMakeTree
 * @routine E0:A12E TitleBitsOpen
 * WHAT IT DOES: Builds the tree from the table at the start of the packed picture, and sets the reader behind it.
 * HOW: The table's first byte is the picture's first light, the second the number of forks. Each fork has two bytes: how
 * many forks its two branches pass over. Then come the values, one more than the forks, a byte each.
 */
int TitleBitsOpen(TitleBits *reader, const u8 *packed)
{
    int forks = packed[1];
    const u8 *fork = packed + 2;
    const u8 *values = fork + forks * 2;

    assert(forks > 0);
    *reader = (TitleBits){ .from = values + forks + 1 };
    for (int i = 0; i < forks; i++) {
        reader->fork[i].to[0] = branch(values, forks + 1, i + 1 + fork[i * 2]);
        reader->fork[i].to[1] = branch(values, forks + 1, i + 1 + fork[i * 2 + 1]);
    }
    return packed[0];
}

/*
 * @routine E0:A14E TitleBitsReadCode
 * WHAT IT DOES: Reads one code and gives the value it stands for.
 * HOW: A 0 bit takes a fork's first branch, a 1 bit the second. Bits come 16 at a time, the first byte's highest first.
 */
static u8 TitleBitsReadCode(TitleBits *reader)
{
    u16 at = 0;

    do {
        if (reader->left == 0) {
            reader->bits = (u16)(reader->from[0] << 8 | reader->from[1]);
            reader->from += 2;
            reader->left = 16;
        }
        at = reader->fork[at].to[reader->bits >> 15];
        reader->bits = (u16)(reader->bits << 1);
        reader->left--;
    } while ((at & TITLE_BITS_VALUE) == 0);
    return (u8)at;
}

/*
 * @routine E0:A1A7 TitleBitsReadNumber
 * WHAT IT DOES: Reads the next number.
 * HOW: A value from 128 on is a run of zeros, one more than it is above 128. The others are numbers of seven bits with a
 * sign.
 */
int TitleBitsReadNumber(TitleBits *reader)
{
    enum { RUN = 128, NEGATIVE = 64 };
    int value;

    if (reader->zeros > 0) {
        reader->zeros--;
        return 0;
    }
    value = TitleBitsReadCode(reader);
    if (value >= RUN) {
        reader->zeros = (u8)(value - RUN);
        return 0;
    }
    return value >= NEGATIVE ? value - RUN : value;
}
