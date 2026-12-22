/* The title program's helpers for bits and for filling and moving memory. */
#include "som.h"

/*
 * @routine E0:C34D TitleBitOfNumber
 * WHAT IT DOES: Makes the word in which one bit is set.
 * HOW: Shifts a 1 up as many times as the number's low four bits say.
 * WAITS: no.
 * Entry: the bit's number. Exit: the word.
 */
u16 TitleBitOfNumber(u8 number)
{
    return (u16)(1u << (number & 0x0F));
}

/*
 * @routine E0:C365 TitleHighestBit
 * WHAT IT DOES: Finds the highest bit that is set in a word.
 * HOW: Shifts the word up until a 1 falls out.
 * WAITS: no.
 * Entry: the word. Exit: the bit's number, or $FF for a word of 0.
 */
u16 TitleHighestBit(u16 word)
{
    u16 bit;

    for (bit = 16; bit != 0; bit--) {
        if ((word & 0x8000) != 0) {
            return (u16)(bit - 1);
        }
        word = (u16)(word << 1);
    }
    return 0x00FF;
}

/*
 * @routine E0:C37D TitleMemoryFill
 * WHAT IT DOES: Fills a stretch of bank 7F with one byte.
 * HOW: Sets the first byte. More than 128 are filled by copying the stretch onto itself one byte further
 * on; fewer in words, after the first byte if the number is odd.
 * WAITS: no.
 * Entry: the byte, the address in bank 7F, how many bytes. Exit: nothing.
 */
void TitleMemoryFill(u8 value, u16 at, u16 bytes)
{
    if (bytes == 0) {
        return;
    }
    wr8(title_record_head + at, value);
    if (bytes > 0x80) {
        (void)TitleMemoryCopyUp((u16)(bytes - 1), at, (u16)(at + 1));
        return;
    }
    if ((bytes & 1) != 0) {
        at = (u16)(at + 1);
        bytes--;
    }
    for (; bytes != 0; bytes = (u16)(bytes - 2)) {
        wr16(title_record_head + at, W(value, value));
        at = (u16)(at + 2);
    }
}

/*
 * @routine E0:C3BF TitleMemoryCopyUp
 * WHAT IT DOES: Copies a stretch of bank 7F, from its first byte on.
 * HOW: 21 bytes and more with a block move that the original puts together on the stack and makes in pieces
 * of up to 256 bytes, with interrupts off during each. Fewer in words, after one single byte if the number is
 * odd.
 * WAITS: no.
 * Entry: how many bytes, from where, to where, both in bank 7F. Exit: the address behind the source.
 */
u16 TitleMemoryCopyUp(u16 bytes, u16 from, u16 to)
{
    if (bytes >= 21) {
        move_up(title_record_head + to, title_record_head + from, bytes);
        return (u16)(from + bytes);
    }
    if ((bytes & 1) != 0) {
        wr8(title_record_head + to, rd8(title_record_head + from));
        from = (u16)(from + 1);
        to = (u16)(to + 1);
        bytes--;
    }
    for (; bytes != 0; bytes = (u16)(bytes - 2)) {
        wr16(title_record_head + to, rd16(title_record_head + from));
        from = (u16)(from + 2);
        to = (u16)(to + 2);
    }
    return from;
}

/*
 * @routine E0:C44E TitleMemoryCopyFar
 * WHAT IT DOES: Copies a stretch of memory from any bank to any other.
 * HOW: 17 bytes and more with a block move that the original puts together on the stack and makes in pieces
 * of up to 256 bytes, with interrupts off during each; it stays inside the two banks. Fewer in words, after
 * one single byte if the number is odd. An original bug: that byte is loaded over the count, so that what
 * follows goes by its value and not by the number asked for: 1 ends the copy, any other has half of the value
 * less 1 copied in words, where 2 stands for 65,536 and 0 for 32,767.
 * WAITS: no.
 * Entry: to where and its bank, from where and its bank, how many bytes. Exit: nothing.
 */
void TitleMemoryCopyFar(u16 to, u8 to_bank, u16 from, u8 from_bank, u16 bytes)
{
    u32 target = AT(to_bank, to), source = AT(from_bank, from);
    u16 i = 0, left = bytes, words;

    if (bytes == 0) {
        return;
    }
    if (bytes >= 17) {
        move_up(target, source, bytes);
        return;
    }
    if ((bytes & 1) != 0) {
        u8 single = rd8(source);

        wr8(target, single);
        i = 1;
        left = (u16)(single - 1);
        if (left == 0) {
            return;
        }
    }
    words = left >> 1;
    do {
        wr16(target + i, rd16(source + i));
        i = (u16)(i + 2);
        words--;
    } while (words != 0);
}

/*
 * @routine E0:C4DC TitleMemoryCopyDown
 * WHAT IT DOES: Copies a stretch of bank 7F, from its last byte back, so that it can be moved up onto itself.
 * HOW: 21 bytes and more with a block move that the original puts together on the stack and makes in pieces
 * of up to 256 bytes, with interrupts off during each. Fewer in words, after one single byte if the number is
 * odd.
 * WAITS: no.
 * Entry: how many bytes, from where, to where, both the first byte's address in bank 7F. Exit: nothing.
 */
void TitleMemoryCopyDown(u16 bytes, u16 from, u16 to)
{
    from = (u16)(from + bytes);
    to = (u16)(to + bytes);
    if (bytes >= 21) {
        move_down(title_record_head + (u16)(to - 1), title_record_head + (u16)(from - 1), bytes);
        return;
    }
    if ((bytes & 1) != 0) {
        from = (u16)(from - 1);
        to = (u16)(to - 1);
        wr8(title_record_head + to, rd8(title_record_head + from));
        bytes--;
    }
    for (; bytes != 0; bytes = (u16)(bytes - 2)) {
        from = (u16)(from - 2);
        to = (u16)(to - 2);
        wr16(title_record_head + to, rd16(title_record_head + from));
    }
}
