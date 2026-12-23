/* The title program's random numbers: a ring of fifteen bytes, each made from the two before it in the ring. */
#include "title/program.h"

#include <assert.h>

enum { RING = 15 };

static KEEP_HERE u8 ring[RING];
static KEEP_HERE int place;          /* of the byte made last */

/*
 * @routine E0:C25B TitleRandomByte
 * WHAT IT DOES: Makes the next byte: the one before it less the one that stood in its place, modulo 256.
 */
static u8 TitleRandomByte(void)
{
    u8 before = ring[place];

    place = (place + 1) % RING;
    ring[place] = (u8)(before - ring[place]);
    return ring[place];
}

/*
 * @routine E0:C288 TitleRandomBelow
 * @routine E0:C365 TitleHighestBit
 * WHAT IT DOES: Makes a number from 0 to one less than the limit.
 * HOW: Cuts bytes to as many bits as the largest number has, and draws until one is below the limit.
 */
int TitleRandomBelow(int limit)
{
    int mask = 1, number;

    assert(limit >= 1 && limit <= 256);
    if (limit == 1)
        return 0;
    while (mask < limit - 1)
        mask = mask * 2 + 1;
    do
        number = TitleRandomByte() & mask;
    while (number >= limit);
    return number;
}

/*
 * @routine E0:C2D9 TitleRandomSeed
 * WHAT IT DOES: Fills the ring from a seed, 0 for a fixed one.
 * HOW: A shift register, which gets a 1 at its top when just one of its bits 0 and 14 is set, runs until its lowest bit is
 * 1; the eight bits above that one are the next byte. All fifteen are made again as long as there is a bit that none of
 * them has.
 */
void TitleRandomSeed(u16 seed)
{
    enum { FIXED_SEED = 0x7524, BIT_0 = 0x0001, BIT_14 = 0x4000, TOP = 0x8000 };
    u16 state = seed != 0 ? seed : FIXED_SEED;
    u8 seen;

    do {
        seen = 0;
        for (int i = 0; i < RING; i++) {
            do {
                if (((state & BIT_0) != 0) != ((state & BIT_14) != 0))
                    state |= TOP;
                state >>= 1;
            } while ((state & 1) == 0);
            ring[i] = (u8)(state >> 1);
            seen |= ring[i];
        }
    } while (seen != 0xFF);
    place = 0;
}
