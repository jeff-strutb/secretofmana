/* actor_random.c: the big enemies' random numbers: 55 bytes that are mixed with each other, one at each call. */
#include "actor/actor_math.h"

#include <string.h>

#include "data/data.h"
#include "sprite/script_run.h"

enum { RING_SIZE = 55, RING_APART = 31 };

static KEEP struct {
    u8 bytes[RING_SIZE];
    u8 first, second;           /* two places in it */
} ring;

static u8 next_place(u8 place)
{
    return place + 1 == RING_SIZE ? 0 : (u8)(place + 1);
}

/*
 * @routine C2:302C ActorRandomByte
 * @routine C2:3048 ActorRandomStep
 * WHAT IT DOES: The next random byte: both places move on, then the byte at the first is mixed with that at the second.
 */
static u8 random_byte(void)
{
    ring.first = next_place(ring.first);
    ring.second = next_place(ring.second);
    return ring.bytes[ring.first] ^= ring.bytes[ring.second];
}

/*
 * @routine C2:300B ActorRandom
 * WHAT IT DOES: A random number from 0 to a highest one; 0 as the highest stands for 255.
 * HOW: The byte times (highest + 1) / 256. With 255 itself as the highest that factor is 0 in 8 bits, so the answer is
 * always 0.
 */
int ActorRandom(int highest)
{
    int byte = random_byte();
    int product;

    if (highest == 0)
        return byte;
    product = byte * (u8)(highest + 1);
    walk_on_mark_low((u32)product);
    return product >> 8;
}

/*
 * @routine C2:3057 ActorRandomStart
 * WHAT IT DOES: Sets the random numbers going from a seed.
 * HOW: The bytes are always the same to begin with. The seed only says where the first place starts; the second is 31
 * bytes further on.
 */
void ActorRandomStart(u8 seed)
{
    int product = seed * RING_SIZE;

    memcpy(ring.bytes, data.random_first_bytes, RING_SIZE);
    walk_on_mark_low((u32)product);
    ring.first = (u8)(product >> 8);
    ring.second = (u8)((ring.first + RING_APART) % RING_SIZE);
}
