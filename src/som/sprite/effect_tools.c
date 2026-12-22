/* Spell effects: small tools for random numbers, bits, and filling and copying work RAM. */
#include "som.h"

/*
 * @routine C1:46B0 EffectRandom
 * WHAT IT DOES: Hands out a random number.
 * HOW: Calls the game's own routine for it, far, at C0:0018.
 * WAITS: no.
 * Entry: nothing. Exit: the number.
 */
u16 EffectRandom(void)
{
    return StatusDoorRandom();
}

/*
 * @routine C1:46C3 EffectRandomBelow
 * WHAT IT DOES: Hands out a random number below a limit.
 * HOW: Cuts random numbers down to as many bits as the largest result needs, and draws again
 * until one is below the limit. With limit 1 none is drawn.
 * WAITS: no.
 * Entry: the limit in A's low byte, 0 for 256. Exit: the number.
 */
u16 EffectRandomBelow(u16 wanted)
{
    u16 limit = LO(wanted);
    u16 mask, number;

    if (limit == 0) {
        limit = 0x0100;
    }
    if (limit == 1) {
        return 0;
    }
    mask = 0x01FF >> (8 - EffectHighestBit((u16)(limit - 1)));
    do {
        number = EffectRandom() & mask;
    } while (number >= limit);
    return number;
}

/*
 * @routine C1:4708 EffectBitOf
 * WHAT IT DOES: Was to make the word with one bit set; nothing calls it.
 * HOW: Moves a 1 up by the number's low four bits. The original leaves it in X, which nobody
 * reads.
 * WAITS: no.
 * Entry: the bit's number. Exit: nothing.
 */
void EffectBitOf(u8 number)
{
    u16 bit = (u16)(1u << (number & 0x0F));

    (void)bit;
}

/*
 * @routine C1:4720 EffectHighestBit
 * WHAT IT DOES: Finds the highest bit that is set in a word.
 * HOW: Moves the word up until a bit falls out.
 * WAITS: no.
 * Entry: the word. Exit: the bit's number, 0 to 15, or $FFFF if none is set.
 */
u16 EffectHighestBit(u16 word)
{
    u16 bit;

    for (bit = 16; bit != 0; bit--) {
        if ((word & 0x8000) != 0) {
            return (u16)(bit - 1);
        }
        word = (u16)(word << 1);
    }
    return 0xFFFF;
}

/*
 * @routine C1:4738 EffectMemoryFill
 * WHAT IT DOES: Fills work RAM with a byte.
 * HOW: Writes the first byte alone, then, if the length is odd, goes one on, and fills two
 * bytes at a time. Original bug: with length 0 it fills all 64 KB.
 * WAITS: no.
 * Entry: the byte, the address, the length. Exit: nothing.
 */
void EffectMemoryFill(u8 fill, u16 to, u16 length)
{
    wr8(record_head + to, fill);
    if ((length & 1) != 0) {
        to = (u16)(to + 1);
        length--;
        if (length == 0) {
            return;
        }
    }
    do {
        wr16(record_head + to, W(fill, fill));
        to = (u16)(to + 2);
        length = (u16)(length - 2);
    } while (length != 0);
}

/*
 * @routine C1:4761 EffectMemoryCopy
 * WHAT IT DOES: Copies bytes inside work RAM, from the first to the last.
 * HOW: An odd length has one byte copied first, the rest goes two at a time.
 * WAITS: no.
 * Entry: the length, the source, the destination. Exit: the source's address as far as it got.
 */
u16 EffectMemoryCopy(u16 length, u16 from, u16 to)
{
    u16 words;

    if (length == 0) {
        return from;
    }
    if ((length & 1) != 0) {
        wr8(record_head + to, rd8(record_head + from));
        from = (u16)(from + 1);
        to = (u16)(to + 1);
    }
    for (words = length >> 1; words != 0; words--) {
        wr16(record_head + to, rd16(record_head + from));
        from = (u16)(from + 2);
        to = (u16)(to + 2);
    }
    return from;
}

/*
 * @routine C1:479D EffectMemoryCopyFar
 * WHAT IT DOES: Copies bytes from any bank to any other; nothing calls it.
 * HOW: As EffectMemoryCopy. The two 24-bit addresses lie on the stack one behind the other, so
 * the middle word holds the destination's bank and the source's low byte.
 * WAITS: no.
 * Entry: on the stack, the destination, the source and the length. Exit: nothing.
 */
void EffectMemoryCopyFar(u16 to_address, u16 to_bank_from_low, u16 from_high_bank, u16 length)
{
    u32 to = AT(LO(to_bank_from_low), to_address);
    u32 from = AT(HI(from_high_bank), W(LO(from_high_bank), HI(to_bank_from_low)));
    u16 i = 0;
    u16 words;

    if (length == 0) {
        return;
    }
    if ((length & 1) != 0) {
        wr8(to, rd8(from));
        i = 1;
    }
    for (words = length >> 1; words != 0; words--) {
        wr16(to + i, rd16(from + i));
        i = (u16)(i + 2);
    }
}

/*
 * @routine C1:47EC EffectSignExtend
 * WHAT IT DOES: Was to make a signed byte into a signed word; nothing calls it.
 * HOW: Bit 7 decides whether the high byte becomes $FF or 0. The original leaves the word in X,
 * which nobody reads.
 * WAITS: no.
 * Entry: the byte. Exit: nothing.
 */
void EffectSignExtend(u16 byte)
{
    u16 word = (byte & 0x0080) != 0 ? (byte | 0xFF00) : (byte & 0x00FF);

    (void)word;
}
