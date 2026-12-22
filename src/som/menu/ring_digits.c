/* The digits of the numbers in the ring's caption, and the values some of the numbers come from. */
#include "som.h"

enum { ALL_DIGITS = 0x10 };                 /* bit of $1802: zeros in front are written too */
enum { SIGN_BLANK = VER(0x80, 0xFF) };
enum { ITEM_SLOTS = 0x0F };

/*
 * @routine D0:D7F9 RingWriteDigitOf
 * WHAT IT DOES: Writes how often a unit (100 or 10) goes into a number, as one digit.
 * HOW: Divides and goes on into the routine that writes the digit.
 * WAITS: no.
 * Entry: the unit, where the digit goes, the number. Exit: where the next one goes, what is left of the
 * number.
 */
struct r_x16_y16 RingWriteDigitOf(u8 unit, u16 to, u16 number)
{
    struct r_a8_y16 parts = RingDivide(unit, number);
    to = RingWriteDigit(parts.a, to);
    return (struct r_x16_y16){ to, parts.y };
}

/*
 * @routine D0:D7FD RingWriteDigit
 * WHAT IT DOES: Writes one digit into the caption's text, or a blank for a zero in front.
 * HOW: Bit 4 of $1802 says that zeros count; the first digit that is not 0 sets it. In English the digits
 * are the signs from $B5 on; a value with bit 7 is written as it is. In Japanese a digit is the code $60
 * and the digit with bit 7 set, and a blank is one byte.
 * WAITS: no.
 * Entry: the digit, where it goes. Exit: where the next one goes.
 */
u16 RingWriteDigit(u8 digit, u16 to)
{
    if (!(rd8(ring_flags) & ALL_DIGITS)) {
        if (digit == 0) {
            wr8(AT(0x00, to), SIGN_BLANK);
            return (u16)(to + 1);
        }
        set8(ring_flags, ALL_DIGITS);
    }
#if JP
    wr8(AT(0x00, to), 0x60);
    to = (u16)(to + 1);
    wr8(AT(0x00, to), digit | 0x80);
#else
    if (!(digit & 0x80)) {
        digit = (u8)(digit + 0xB5);
    }
    wr8(AT(0x00, to), digit);
#endif
    return (u16)(to + 1);
}

/*
 * @routine D0:D9B4 RingItemCount
 * WHAT IT DOES: Tells how many of an item the party has.
 * HOW: The upper three bits of the pack's byte for it.
 * WAITS: no.
 * Entry: the slot. Exit: how many.
 */
u16 RingItemCount(u8 slot)
{
    return RingItemByte(slot) >> 5;
}

/*
 * @routine D0:D9BF RingItemByte
 * WHAT IT DOES: Reads the pack's byte for one of the item slots.
 * HOW: The items begin at $CC48; the slot counts from 0 to 15.
 * WAITS: no.
 * Entry: the slot. Exit: the byte: item in the lower five bits, how many in the upper three.
 */
u16 RingItemByte(u8 slot)
{
    return rd8(pack_items + (slot & ITEM_SLOTS));
}

/*
 * @routine D0:D9CE RingWorkOutMember
 * WHAT IT DOES: Has the numbers of the character whose ring is open worked out anew.
 * HOW: A character's record is 512 bytes, so his number, doubled, is the high byte of its place.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingWorkOutMember(void)
{
    u8 twice = (u8)(rd16(ring_character) << 1);
    StatusDoorActorUpdate_a16(W(twice & 6, 0));
}

/*
 * @routine D0:D9DE RingArmorDefense
 * WHAT IT DOES: Looks up the defense a piece of armor gives.
 * HOW: The second of the ten bytes the table at D0:3ED0 has for each piece.
 * WAITS: no.
 * Entry: the piece's code; the upper two bits do not count. Exit: its defense.
 */
u8 RingArmorDefense(u8 armor)
{
    u16 entry = (u16)((armor & 0x3F) * 10);
    return LO(rd16(armour_data + 1 + entry));
}
