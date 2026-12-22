/* Small helpers of the sprite programs: a random byte and the highest bit of a word. The
   compiler put a copy into every module; most of the copies are never called. */
#include "som.h"

/* Number of the highest bit that is set, 0 to 15, or $FF if there is none. */
static u16 highest_bit(u16 bits)
{
    for (u16 number = 16; number != 0; number--) {
        bool out = (bits & 0x8000) != 0;

        bits = (u16)(bits << 1);
        if (out) {
            return (u16)(number - 1);
        }
    }
    return 0x00FF;
}

/*
 * @routine C1:26FB SpriteRandom
 * WHAT IT DOES: Gives a random byte.
 * HOW: Calls the game's own source of them in bank C0.
 * WAITS: no.
 * Entry: nothing. Exit: the byte.
 */
u8 SpriteRandom(void)
{
    return LO(StatusDoorRandom());
}

/*
 * @routine C1:2710 SpriteHighestBit
 * WHAT IT DOES: Finds the highest bit that is set in a word.
 * HOW: Shifts the word up until a bit falls out.
 * WAITS: no.
 * Entry: the word. Exit: the bit's number, 0 to 15, or $FF for the word 0.
 */
u16 SpriteHighestBit(u16 bits)
{
    return highest_bit(bits);
}

/*
 * @routine C1:2729 SpriteSpareHighestBit1
 * WHAT IT DOES: A copy of the search for the highest bit that nothing calls.
 * HOW: The same loop.
 * WAITS: no.
 * Entry: the word. Exit: nothing that anybody reads.
 */
void SpriteSpareHighestBit1(u16 bits)
{
    (void)highest_bit(bits);
}

/*
 * @routine C1:275A SpriteSpareRandom1
 * WHAT IT DOES: A copy of the random byte that nothing calls.
 * HOW: The same call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing that anybody reads.
 */
void SpriteSpareRandom1(void)
{
    (void)StatusDoorRandom();
}

/*
 * @routine C1:276F SpriteSpareHighestBit2
 * WHAT IT DOES: A copy of the search for the highest bit that nothing calls.
 * HOW: The same loop.
 * WAITS: no.
 * Entry: the word. Exit: nothing that anybody reads.
 */
void SpriteSpareHighestBit2(u16 bits)
{
    (void)highest_bit(bits);
}

/*
 * @routine C1:279F SpriteSpareRandom2
 * WHAT IT DOES: A copy of the random byte that nothing calls.
 * HOW: The same call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing that anybody reads.
 */
void SpriteSpareRandom2(void)
{
    (void)StatusDoorRandom();
}

/*
 * @routine C1:27B4 SpriteSpareHighestBit3
 * WHAT IT DOES: A copy of the search for the highest bit that nothing calls.
 * HOW: The same loop.
 * WAITS: no.
 * Entry: the word. Exit: nothing that anybody reads.
 */
void SpriteSpareHighestBit3(u16 bits)
{
    (void)highest_bit(bits);
}
