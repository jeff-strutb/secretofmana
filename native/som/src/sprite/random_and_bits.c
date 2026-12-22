/* Small helpers of the animations' scripts: a random byte, and the highest bit of a word. */
#include "sprite/random_and_bits.h"

#include "menu/status_random.h"

/*
 * @routine C1:26FB SpriteRandom
 * WHAT IT DOES: Gives a random byte from the game's one source.
 */
u8 SpriteRandom(void) { return StatusRandom(); }

/*
 * @routine C1:2710 SpriteHighestBit
 * WHAT IT DOES: Finds the highest bit that is set in a word.
 */
int SpriteHighestBit(u16 bits)
{
    int number = -1;

    for (; bits != 0; bits >>= 1)
        number++;
    return number;
}
