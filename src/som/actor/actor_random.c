/* The actors' random numbers: 55 bytes that are mixed with each other, one at each call. */
#include "som.h"

/*
 * The generator keeps a ring of 55 bytes and two places in it, 24 apart one way and 31 the other. Each call
 * moves both places on by one and mixes the byte at one into the byte at the other.
 */
enum { RING_SIZE = 55, RING_APART = 31 };

/*
 * @routine C2:300B ActorRandom
 * WHAT IT DOES: A random number from 0 to a highest one.
 * HOW: Takes the next random byte. With a highest number above 0 the byte times (highest + 1) is worked out
 * by the hardware and the high byte of the product is the answer; with 0 the byte itself is the answer, so 0
 * means any number from 0 to 255.
 * WAITS: no.
 * Entry: highest, the highest number wanted, 0 for a whole byte. Exit: the number, the place in the ring that
 * was used, 0 for y, and whether the number is 0.
 */
struct r_a16_x16_y16_z ActorRandom(u8 highest)
{
    struct r_a8_x8 byte = ActorRandomByte();
    u16 number;

    wr8(multiply_a, byte.a);
    if (highest != 0) {
        wr8(multiply_b, (u8)(highest + 1));
        ActorMultiplyBytes();
        number = rd8(product_low + 1);
    } else {
        number = rd8(multiply_a);
    }
    return (struct r_a16_x16_y16_z){ number, byte.x, 0, number == 0 };
}

/*
 * @routine C2:302C ActorRandomByte
 * WHAT IT DOES: The next random byte.
 * HOW: Moves both places on, then the byte at the first place takes the exclusive or with the byte at the
 * second.
 * WAITS: no.
 * Entry: nothing. Exit: the byte, and the place in the ring where it stands.
 */
struct r_a8_x8 ActorRandomByte(void)
{
    u8 second = ActorRandomStep(0);
    u8 first;
    u8 mixed;

    (void)ActorRandomStep(second);
    second = rd8(random_places + 1);
    wr8(multiply_a, rd8(random_ring + second));
    first = rd8(random_places);
    mixed = rd8(random_ring + first);
    mixed ^= rd8(multiply_a);
    wr8(random_ring + first, mixed);
    return (struct r_a8_x8){ mixed, first };
}

/*
 * @routine C2:3048 ActorRandomStep
 * WHAT IT DOES: Moves one of the two places on by one byte.
 * HOW: After the 55th byte comes the first again.
 * WAITS: no.
 * Entry: which, 0 for the first place, 1 for the second. Exit: which + 1.
 */
u8 ActorRandomStep(u8 which)
{
    (void)inc8(random_places + which);
    if (rd8(random_places + which) == RING_SIZE) {
        wr8(random_places + which, 0);
    }
    return (u8)(which + 1);
}

/*
 * @routine C2:3057 ActorRandomStart
 * WHAT IT DOES: Sets the random numbers going from a seed.
 * HOW: Copies the 55 starting bytes from ROM. The seed only chooses where in the ring the first place starts
 * (seed * 55 / 256); the second starts 31 bytes further on.
 * WAITS: no.
 * Entry: seed. Exit: nothing.
 */
void ActorRandomStart(u8 seed)
{
    u8 i;
    u8 second;

    wr8(random_places, seed);
    for (i = 0; i != RING_SIZE; i++) {
        wr8(random_ring + i, rd8(random_first_bytes + i));
    }
    wr8(multiply_a, rd8(random_places));
    wr8(multiply_b, RING_SIZE);
    ActorMultiplyBytes();
    second = rd8(product_low + 1);
    wr8(random_places, second);
    second = (u8)(second + RING_APART);
    if (second >= RING_SIZE) {
        second = (u8)(second - RING_SIZE);
    }
    wr8(random_places + 1, second);
}
