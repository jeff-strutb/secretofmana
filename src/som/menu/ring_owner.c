/* Whose ring menu it is: the player who opened it, the character it is for, and the entry it remembers. */
#include "som.h"

enum { RING_ITEMS = 0, RING_MAGIC = 1, RING_SETTINGS = 2, RING_WEAPONS = 3 };
enum { GEAR_RINGS = 0x08, INNER_CHOICE = 0x80 };        /* bits of $1803 */
enum { DRIVEN_BY = 7, PAD_ACTS = 0x80 };    /* a player's byte: its character, and that it asked */
enum { GIRL = 1 };

/*
 * @routine C0:6A5B RingNoteFirstOwner
 * WHAT IT DOES: Notes in the ring's flags whether owner number 0 opened it; the sprites' colours go by it.
 * HOW: Bit 0 of $1802 is set when $1820 is 0 and cleared otherwise.
 * WAITS: no.
 * Entry: the owner's number in $1820. Exit: nothing.
 */
void RingNoteFirstOwner(void)
{
    u8 flags = rd8(ring_flags);

    if (rd8(ring_scratch_word) == 0) {
        flags |= 1;
    } else {
        flags &= 0xFE;
    }
    wr8(ring_flags, flags);
}

/*
 * @routine C0:6A73 RingFindPad
 * WHAT IT DOES: Finds which player drives a character and keeps that player's number for the ring.
 * HOW: Compares the character's bit with the first two players' bytes; if neither has it, it is the third.
 * The player goes as a bit into the top three bits of $1802 and as a number into $1836.
 * WAITS: no.
 * Entry: the character's bit (1, 2 or 4). Exit: nothing.
 */
void RingFindPad(u8 character_bit)
{
    u8 pad_bit = 1;

    if ((rd8(player_hero_bits) & DRIVEN_BY) != character_bit) {
        pad_bit = 2;
        if ((rd8(player_hero_bits + 1) & DRIVEN_BY) != character_bit) {
            pad_bit = 4;
        }
    }
    wr8(ring_flags, (u8)((rd8(ring_flags) & 0x1F) | pad_bit << 5));
    wr8(ring_pad_number, pad_bit >> 1);
}

/*
 * @routine C0:6AA5 ShopRingFindCustomer
 * WHAT IT DOES: Sets the ring up for a shop: the customer is the character of the player who asked, and
 * the shop's list of goods is looked up.
 * HOW: The first player's byte with bit 7 set names the character (the third player's is taken without a
 * look). The shop's number in $1840 leads through the table at D8:FB80 to its list, whose address goes to
 * $183C.
 * WAITS: no.
 * Entry: the shop's number in $1840, the owner's number in $1820. Exit: nothing.
 */
void ShopRingFindCustomer(void)
{
    wr8(ring_kind, RING_ITEMS);
    RingNoteFirstOwner();

    u8 player = rd8(player_hero_bits);
    if (!(player & PAD_ACTS)) {
        player = rd8(player_hero_bits + 1);
        if (!(player & PAD_ACTS)) {
            player = rd8(player_hero_bits + 2);
        }
    }
    u8 who = (player & DRIVEN_BY) >> 1;
    wr8(ring_character, who);
    wr8(ring_opener, who);
    RingFindPad(who == 0 ? 1 : (u8)(who << 1));

    u16 entry = (u16)((rd16(ring_opener_record) & 0xFF) << 1);
    entry = (u16)(entry + rd16(shop_lists_pointer));
    wr16(ring_goods, rd16(ring_data_bank + entry));
}

/*
 * @routine C0:6ADE RingPickOther
 * WHAT IT DOES: When the ring was asked for another character than the opener's own, picks the one it
 * shows.
 * HOW: The character the last ring was for is tried first, then the next one in the table at C0:6B46; if
 * neither is free, the table's entry after that is taken as it is. The character's bit becomes its number
 * in $1808.
 * WAITS: no.
 * Entry: the two characters' codes. Exit: the second code if they are the same, else what the last test
 * left.
 */
u8 RingPickOther(u8 opener, u8 asked)
{
    wr8(ring_scratch_word, opener);
    if (asked == rd8(ring_scratch_word)) {
        return asked;
    }
    u8 candidate = rd8(ring_other_character);
    struct r_a8_y8_z found = RingIsCharacterFree(candidate, asked);
    u8 bit = found.a;
    if (found.z) {
        candidate++;
        found = RingIsCharacterFree(candidate, found.y);
        bit = found.z ? rd8(ring_other_bits + 1 + candidate) : found.a;
    }
    wr8(ring_character, bit >> 1);
    return found.y;
}

/*
 * @routine C0:6B03 RingDrivenCharacters
 * WHAT IT DOES: Tells which characters are driven by a player.
 * HOW: The three players' bytes, put together.
 * WAITS: no.
 * Entry: nothing. Exit: a bit for each character that a player has.
 */
u8 RingDrivenCharacters(void)
{
    u8 driven = rd8(player_hero_bits);
    driven |= rd8(player_hero_bits + 1);
    driven |= rd8(player_hero_bits + 2);
    return driven;
}

/*
 * @routine C0:6B0A RingIsCharacterFree
 * WHAT IT DOES: Tests whether a character can be given a ring by somebody else: no player drives it, it is
 * there, and it is not down.
 * HOW: The character's bit comes from C0:6B46. Its record at $E000, $E200 or $E400 must begin with 1, and
 * bit 7 of its byte $191 must be clear; that bit is left in $1821.
 * WAITS: no.
 * Entry: the place in the table; a value that is handed back when the first test fails. Exit: the
 * character's bit, or 0 with `z` set; and the value the last test looked at.
 */
struct r_a8_y8_z RingIsCharacterFree(u8 candidate, u8 kept)
{
    u8 driven = RingDrivenCharacters();
    u8 bit = (u8)~driven & rd8(ring_other_bits + candidate);
    if (bit == 0) {
        return (struct r_a8_y8_z){ 0, kept, true };
    }
    u16 record = (u16)(0xE000 + ((bit & 6) << 8));
    u8 present = LO(rd16(at_pointer + record));
    wr16(ring_scratch_word, rd16(actor_condition + record) & 0x8000);
    if (present != 1) {
        return (struct r_a8_y8_z){ 0, present, true };
    }
    u8 down = rd8(ring_scratch_word + 1);
    if (down != 0) {
        return (struct r_a8_y8_z){ 0, down, true };
    }
    return (struct r_a8_y8_z){ bit, 0, false };
}

/* Keeps the chosen entry in the slot of its ring, or, inside the magic ring, with its element. */
static u16 remember_entry(u8 ring)
{
    u16 slot;

    if (ring == RING_ITEMS) {
        slot = PTR(ring_items_entry);
    } else if (ring == RING_SETTINGS) {
        slot = PTR(ring_settings_entry);
    } else {
        bool girl = rd8(ring_character) == GIRL;
        slot = PTR(girl ? ring_girl_entry : ring_sprite_entry);
        if (rd8(ring_pick_flags) & INNER_CHOICE) {
            struct r_a8_x16 element = girl ? RingGirlElement() : RingSpriteElement();
            u8 spell = rd8(ring_entry_number) & 3;
            u8 both = rd8(ring_spell_entries + element.x);
            both = girl ? (u8)((both & 0x03) | spell << 4) : (u8)((both & 0x30) | spell);
            wr8(ring_spell_entries + element.x, both);
            return element.x;
        }
    }
    wr8(DP(at_pointer, slot), rd8(ring_entry_number));
    return slot;
}

/*
 * @routine C0:6B4C RingRemember
 * WHAT IT DOES: Remembers where the ring stands, so that it opens there again: the character's ring, and
 * the entry chosen in it.
 * HOW: $1870 to $1872 keep each character's ring; $1873, $1874 and $1875 the entry of the items, the
 * girl's and the sprite's magic, $1876 the one of the settings. With an element's spells open, the spell
 * goes into the element's byte at $1878: the girl's in bits 4 and 5, the sprite's in bits 0 and 1. The
 * weapon ring keeps no entry, and with the armour rings open nothing is kept. A character that is not the
 * opener's own is noted in $1877.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of the address where the ring was kept, and the low byte of the last
 * slot.
 */
struct r_a16_x8 RingRemember(void)
{
    u16 ring_slot = (u16)(PTR(ring_remembered) + (rd16(ring_character) & 0xFF));
    u16 slot = ring_slot;

    if (!(rd8(ring_pick_flags) & GEAR_RINGS)) {
        wr8(DP(at_pointer, ring_slot), rd8(ring_kind));
        (void)RingEntryNumber();
        u8 ring = rd8(ring_kind);
        if (ring < RING_WEAPONS) {
            slot = remember_entry(ring);
        }
    }
    u8 who = rd8(ring_character);
    if (who != rd8(ring_opener)) {
        wr8(ring_other_character, who);
    }
    return (struct r_a16_x8){ W(HI(ring_slot), who), LO(slot) };
}

/*
 * @routine C0:6BE2 RingEntryNumber
 * WHAT IT DOES: Turns the place on the ring into the number of the entry shown there.
 * HOW: Adds how far the ring was turned when it opened ($182E) and goes round at the number of entries.
 * The result is also kept in $1835.
 * WAITS: no.
 * Entry: nothing. Exit: the entry's number.
 */
u8 RingEntryNumber(void)
{
    u8 entry = rd8(ring_entry);
    entry = (u8)(entry + rd8(ring_turned));
    if (entry >= rd8(ring_count)) {
        entry = (u8)(entry - rd8(ring_count));
    }
    wr8(ring_entry_number, entry);
    return entry;
}
