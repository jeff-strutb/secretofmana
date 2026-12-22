/* The title program's random numbers. */
#include "som.h"

/* Fifteen bytes in a ring, and the place of the one made last. */
enum { RING = 15, RING_AT = 0x02E5 };

/*
 * @routine E0:C25B TitleRandomByte
 * WHAT IT DOES: Makes the next random byte.
 * HOW: Goes on by one in a ring of fifteen bytes and takes the byte there away from the one before it. The
 * result is stored in its place.
 * WAITS: no.
 * Entry: nothing. Exit: the byte in A, with a high byte of 0, and its place in the ring in X.
 */
struct r_a16_x16 TitleRandomByte(void)
{
    u8 before = rd8(title_random_place);
    u8 place = (u8)(before + 1);
    struct r_a16_x16 made;
    u8 value;

    if (place >= RING) {
        place = 0;
    }
    wr8(title_random_place, place);
    value = rd8(title_random_ring + before);
    value = (u8)(value - rd8(title_random_ring + place));
    wr8(title_random_ring + place, value);
    made.a = value;
    made.x = place;
    return made;
}

/*
 * @routine E0:C288 TitleRandomBelow
 * WHAT IT DOES: Makes a random number from 0 to one less than a limit.
 * HOW: Cuts random bytes to as many bits as the largest number has, and tries until one is below the limit.
 * For a limit of 1 the answer is 0 at once.
 * WAITS: no.
 * Entry: the limit in the low byte of A, 0 for 256; X, which is handed back when no byte was made. Exit: the
 * number in A, with a high byte of 0, and in X the place of the last byte in the ring.
 */
struct r_a16_x16 TitleRandomBelow(u16 a, u16 x)
{
    struct r_a16_x16 number = { 0, x };
    u16 limit = LO(a), shift, mask;

    if (limit == 0) {
        limit = 0x0100;
    }
    if (limit == 1) {
        return number;
    }
    shift = (u16)(8 - TitleHighestBit((u16)(limit - 1)));
    mask = 0x01FF;
    do {
        mask >>= 1;
        shift = (u16)(shift - 1);
    } while (shift != 0);
    do {
        number = TitleRandomByte();
        number.a &= mask;
    } while (number.a >= limit);
    return number;
}

/*
 * @routine E0:C2D9 TitleRandomSeed
 * WHAT IT DOES: Fills the ring of random bytes from a seed.
 * HOW: A shift register of 15 bits, fed at the top with bits 0 and 14 where they differ, runs until its
 * lowest bit is 1; the eight bits above that one are the next byte. All fifteen are made again if there is a
 * bit that none of them has set.
 * WAITS: no.
 * Entry: the seed, 0 for a fixed one. Exit: nothing.
 */
void TitleRandomSeed(u16 seed)
{
    enum { FIXED_SEED = 0x7524, TAPS = 0x4001 };
    u16 state = seed != 0 ? seed : FIXED_SEED;
    u8 seen;

    do {
        u16 at = RING_AT;
        int i;

        for (i = 0; i < RING; i++) {
            do {
                u16 taps = state & TAPS;

                if (taps != 0 && taps != TAPS) {
                    state |= 0x8000;
                }
                state >>= 1;
            } while ((state & 1) == 0);
            wr8(title_record_head + at, LO(state >> 1));
            at = (u16)(at + 1);
        }
        at = RING_AT;
        seen = 0;
        for (i = 0; i < RING; i++) {
            seen |= rd8(title_record_head + at);
            at = (u16)(at + 1);
        }
    } while (seen != 0xFF);
    wr8(title_random_place, 0);
}
