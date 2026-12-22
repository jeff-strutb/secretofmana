/* The numbers behind a name in the ring's caption: how many, what it costs, what it does. */
#include "som.h"

enum { RING_MAGIC = 1 };
enum { GIRL = 1 };
enum { ALL_DIGITS = 0x10 };                             /* bit of $1802: zeros in front are written too */
enum { PICKING_TARGET = 0x20, INNER_CHOICE = 0x80 };    /* bits of $1803 */
enum { NAME_BIN = 0x9B, NOTHING = 0xFF };
enum { WEAPON_SLOTS = 0x54 };
/* The caption's text behind the name: the code for a column, then what is written there. */
enum { CODE_COLUMN = 0x59, AFTER_COLUMN = 0x19D6 };

/*
 * @routine D0:D5F3 RingCaptionNumbers
 * WHAT IT DOES: Puts the numbers that belong to the chosen entry into the caption.
 * HOW: In a shop another routine does it. While a target is picked, and at the bin, there are none. Else
 * the ring chooses in the table at D0:D616.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingCaptionNumbers(void)
{
    if (rd8(ring_menu_kind) != 0) {
        ShopRingWritePrice();
        return;
    }
    if (rd8(ring_pick_flags) & PICKING_TARGET) {
        return;
    }
    if (rd8(ring_caption + 3) == NAME_BIN) {
        return;
    }
    RingCaptionNumbersTable((u8)(rd8(ring_kind) << 1));
}

/*
 * @routine D0:D624 RingCaptionItemCount
 * WHAT IT DOES: Puts how many of the chosen item there are into the caption.
 * HOW: The items 6 to 9, of which there is only ever one, get no number. The number is one digit, written
 * behind a sign.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingCaptionItemCount(void)
{
    enum { SINGLE_FIRST = 6, SINGLE_END = 10 };

    u16 item = RingItemByte(RingEntryNumber()) & 0x1F;
    if (item >= SINGLE_FIRST && item < SINGLE_END) {
        return;
    }
#if JP
    wr16(ring_caption + 4, 0x0C5C);
    u16 count = RingItemCount(RingEntryNumber());
    u16 to = RingWriteLastNumber(count, AFTER_COLUMN);
    to = (u16)(to - 2);
    wr16(DP(at_pointer, to), 0x9260);
    wr16(DP(at_pointer + 2, to), 0);
#else
    wr16(ring_caption + 4, 0x1A00 | CODE_COLUMN);
    wr16(DP(at_pointer, AFTER_COLUMN), 0x00CD);
    u16 count = RingItemCount(RingEntryNumber());
    set16(ring_flags, ALL_DIGITS);
    u16 to = RingWriteDigit(count & 0x0F, AFTER_COLUMN + 1);
    wr8(DP(at_pointer + 1, to), 0);
#endif
}

/*
 * @routine D0:D66F RingCaptionMagicPoints
 * WHAT IT DOES: Puts the character's magic points, now and at most, into the caption; before them what the
 * chosen spell costs.
 * HOW: The cost only with an element's spells open. The points are at $E386 for the girl and at $E586 for
 * the sprite child, the most in the byte behind.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingCaptionMagicPoints(void)
{
    wr16(ring_caption + 4, VER(0x1559, 0x0A5C));
    u16 to = AFTER_COLUMN;
    if (rd16(ring_pick_flags) & INNER_CHOICE) {
        wr16(ring_caption + 4, VER(0x1359, 0x085C));
        to = RingWriteNumber(rd16(spell_cost) & 0xFF, to);
    }
    wr16(DP(at_pointer, to), VER(0xAAA7, 0xFB68));
    to = (u16)(to + 2);

    u8 most;
    if (rd16(ring_character) & GIRL) {
        to = RingWriteFirstNumber(LO(rd16(girl_magic_points)), to);
        most = LO(rd16(girl_magic_points_most));
    } else {
        to = RingWriteFirstNumber(LO(rd16(sprite_magic_points)), to);
        most = LO(rd16(sprite_magic_points_most));
    }
    RingWriteSecondNumber(most, to);
    RingCaptionNoNumbers();
}

/*
 * @routine D0:D6BF RingCaptionNoNumbers
 * WHAT IT DOES: Nothing: the settings have no numbers.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingCaptionNoNumbers(void)
{
}

/*
 * @routine D0:D6C0 RingCaptionAttack
 * WHAT IT DOES: Puts the character's attack into the caption, as it is and as it would be with the chosen
 * weapon.
 * HOW: The character's numbers are worked out anew, the weapon in his record ($E1E8) is exchanged for the
 * chosen one, the numbers are worked out again and read, and then all is put back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingCaptionAttack(void)
{
    RingWorkOutMember();
    wr16(ring_caption + 4, VER(0x1559, 0x095C));
    u16 record = rd16(ring_member_record);
    u16 worn = rd16(actor_first_weapon + record);
    u16 attack = rd16(actor_attack + record);
    u16 to = RingWriteFirstNumber(LO(attack), AFTER_COLUMN);

    u8 entry = RingEntryNumber();
    u8 place = WEAPON_SLOTS;
    u8 held;
    do {
        do {
            held = rd8(names_and_pack + place);
            place++;
        } while (held == NOTHING);
        entry--;
    } while (!(entry & 0x80));
    place--;

    u8 weapon = LO(RingThingNumber(held, place));
    record = rd16(ring_member_record);
    wr8(actor_first_weapon + record, weapon);
    RingWorkOutMember();
    record = rd16(ring_member_record);
    attack = rd16(actor_attack + record);
    RingWriteSecondNumber(LO(attack), to);
    record = rd16(ring_member_record);
    wr8(actor_first_weapon + record, LO(worn));
    RingWorkOutMember();
}

/*
 * @routine D0:D720 RingCaptionDefense
 * WHAT IT DOES: Puts the defense of the armor the character wears and of the chosen one into the caption.
 * HOW: The worn one is in the character's numbers at the place RingGearPlaces tells. If the character
 * cannot wear the chosen one, two signs stand for its number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingCaptionDefense(void)
{
    struct r_a16_x16_y16 kind = RingGearPlaces();
    wr16(caption_worn_place, (u16)(kind.y + rd16(ring_member_record)));
    wr16(caption_first_place, kind.x);
    wr16(ring_caption + 4, VER(0x1559, 0x095C));

    u16 worn = rd16(caption_worn_place);
    u8 defense = RingArmorDefense(LO(rd16(member_kind + worn)));
    u16 to = RingWriteFirstNumber(defense, AFTER_COLUMN);

    u16 place = RingEntryPlace(0);
    place = (u16)(place + rd16(caption_first_place));
    u8 thing = LO(rd16(names_and_pack + place));
    u8 who = LO(rd16(ring_character));
    if (GearMayWear(thing, who).a & 1) {
        defense = RingArmorDefense(LO(rd16(names_and_pack + place)));
        RingWriteSecondNumber(defense, to);
        return;
    }
    wr16(DP(at_pointer, to), VER(0xBFBF, 0x8585));
#if JP
    to = (u16)(to + 2);
#else
    wr16(DP(at_pointer + 2, to), 0xBFBF);
    to = (u16)(to + 3);
#endif
    (void)RingWriteEnd(to);
}

/*
 * @routine D0:D787 RingWriteFirstNumber
 * WHAT IT DOES: Writes the first of two numbers and the sign between them.
 * HOW: One sign for magic points, another between old and new.
 * WAITS: no.
 * Entry: the number, where it goes. Exit: where the second number goes.
 */
u16 RingWriteFirstNumber(u8 number, u16 to)
{
    to = RingWriteNumber(number, to);
    if (rd8(ring_kind) == RING_MAGIC) {
        wr8(AT(0x00, to), VER(0xC1, 0xF8));
        return (u16)(to + 1);
    }
    return RingWriteSign(VER(0x00D0, 0xFF68), to);
}

/*
 * @routine D0:D7A5 RingWriteSign
 * WHAT IT DOES: Writes a sign, or the 0 that ends the text.
 * HOW: A word is written, but the English signs are one byte, so what follows covers the second.
 * WAITS: no.
 * Entry: the sign, where it goes. Exit: where the next one goes.
 */
u16 RingWriteSign(u16 sign, u16 to)
{
    wr16(AT(0x00, to), sign);
    return (u16)(to + VER(1, 2));
}

/*
 * @routine D0:D7A9 RingWriteSecondNumber
 * WHAT IT DOES: Writes the second number and ends the text.
 * HOW: Makes the byte a word and goes on.
 * WAITS: no.
 * Entry: the number, where it goes. Exit: nothing.
 */
void RingWriteSecondNumber(u8 number, u16 to)
{
    (void)RingWriteLastNumber(number, to);
}

/*
 * @routine D0:D7AE RingWriteLastNumber
 * WHAT IT DOES: Writes a number and the end of the text.
 * HOW: One after the other.
 * WAITS: no.
 * Entry: the number, where it goes. Exit: behind the end.
 */
u16 RingWriteLastNumber(u16 number, u16 to)
{
    to = RingWriteNumber(number, to);
    return RingWriteEnd(to);
}

/*
 * @routine D0:D7B1 RingWriteEnd
 * WHAT IT DOES: Writes the end of the caption's text.
 * HOW: A 0.
 * WAITS: no.
 * Entry: where it goes. Exit: behind it.
 */
u16 RingWriteEnd(u16 to)
{
    return RingWriteSign(0, to);
}

/*
 * @routine D0:D7B8 RingWriteNumber
 * WHAT IT DOES: Writes a number of up to three digits; on the magic ring of two.
 * HOW: Hundreds, tens, and what is left. The zeros in front are left blank while bit 4 of $1802 is clear;
 * for two digits, and for the last one, it is set.
 * WAITS: no.
 * Entry: the number, where it goes. Exit: behind it.
 */
u16 RingWriteNumber(u16 number, u16 to)
{
    struct r_x16_y16 next = { to, number };

    set8(ring_flags, ALL_DIGITS);
    if (rd8(ring_kind) != RING_MAGIC) {
        clear8(ring_flags, ALL_DIGITS);
        next = RingWriteDigitOf(100, next.x, next.y);
    }
    next = RingWriteDigitOf(10, next.x, next.y);
    set8(ring_flags, ALL_DIGITS);
    return RingWriteDigit(rd8(RDMPYL), next.x);
}

/*
 * @routine D0:D7E2 RingDivide
 * WHAT IT DOES: Divides a word by a byte.
 * HOW: The processor's divider; the original waits with eight idle instructions.
 * WAITS: no.
 * Entry: the divisor, the number. Exit: the low byte of the quotient, the remainder.
 */
struct r_a8_y16 RingDivide(u8 divisor, u16 number)
{
    wr16(WRDIVL, number);
    wr8(WRDIVB, divisor);
    u8 quotient = rd8(RDDIVL);
    u16 rest = rd16(RDMPYL);
    return (struct r_a8_y16){ quotient, rest };
}
