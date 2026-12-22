/* Spell effects: random numbers. */
#include "sprite/effects.h"

#include "menu/status_random.h"
#include "sprite/random_and_bits.h"

/*
 * @routine C1:46C3 EffectRandomBelow
 * @routine C1:46B0 EffectRandom
 * WHAT IT DOES: Hands out a random number below a limit of 1 to 256.
 * HOW: Cuts random numbers down to as many bits as the largest result needs, and draws again until one is below the
 * limit. With limit 1 none is drawn.
 */
int EffectRandomBelow(int limit)
{
    int mask, number;

    if (limit == 1)
        return 0;
    mask = (2 << SpriteHighestBit((u16)(limit - 1))) - 1;
    do {
        number = StatusRandom() & mask;
    } while (number >= limit);
    return number;
}
