/* What cannot be chosen: the entries of a ring that are shown grey, and bags with nothing in them. */
#include "som.h"

enum { MENU_OF_CHARACTER = 0, MENU_SELL = 2, MENU_FORGE = 3 };  /* $1847 */
enum { RING_SETTINGS = 2, RING_WEAPONS = 3 };                   /* $1809 */
enum { NOTHING = 0xFF, WEAPON_KINDS = 8, ENTRY_WORDS = 0x20 };
/* A character's numbers at $1844 are the second part of the actor's record. */
enum { SECOND_PART = 0x0180 };

/*
 * @routine D9:FC90 RingAreBagsEmpty
 * WHAT IT DOES: Tells whether the party has nothing to show on the ring that is to open.
 * HOW: A character's menu needs a piece of armor, one of 36 places in the bags; selling needs that or an
 * item, 48 places. A place is empty from $FE on. In the other menus the answer is always no.
 * WAITS: no.
 * Entry: X and Y, handed back if no place is looked at. Exit: true if there is nothing; else X the place
 * found and Y a count.
 */
struct r_x8_y16_z RingAreBagsEmpty(u8 kept_x, u8 kept_y)
{
    enum { ARMOR = 0x24, COUNT_ARMOR_ONLY = 0x0C, COUNT_END = 0x30, EMPTY = 0xFE };
    u8 menu = rd8(ring_menu_kind);
    u16 place = ARMOR, count;

    if (menu == MENU_OF_CHARACTER) {
        count = COUNT_ARMOR_ONLY;
    } else if (menu == MENU_SELL) {
        count = 0;
    } else {
        return (struct r_x8_y16_z){ kept_x, kept_y, false };
    }
    for (; count < COUNT_END; count++) {
        if (rd8(names_and_pack + place) < EMPTY) {
            return (struct r_x8_y16_z){ LO(place), count, false };
        }
        place++;
    }
    return (struct r_x8_y16_z){ LO(place), count, true };
}

/*
 * @routine D9:FCBD RingMarkRefusedFar
 * WHAT IT DOES: Far door to the marking of what cannot be chosen.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingMarkRefusedFar(void)
{
    RingMarkRefused();
}

/*
 * @routine D9:FCC1 RingMarkRefused
 * WHAT IT DOES: Marks the entries of the ring that cannot be chosen now.
 * HOW: At the smith's these are the weapons whose level is 8 or as high as their orbs allow. Else, if bit 2
 * of the second byte of the character's ailments is set, everything is refused; if not, the table at D9:FD10
 * has a routine for each ring, with a mask of the ailments that forbid it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingMarkRefused(void)
{
    enum { HIGHEST_LEVEL = 8, AILMENT_NOTHING_GOES = 0x04 };

    if (rd8(ring_menu_kind) == MENU_FORGE) {
        u16 entry = 0;
        for (u16 kind = 0; kind < WEAPON_KINDS; kind++) {
            if (rd8(weapon_kinds_owned + kind) == NOTHING) {
                continue;
            }
            u8 level = rd8(weapon_levels + kind);
            if (level >= HIGHEST_LEVEL || level >= rd8(weapon_orbs + kind)) {
                RingRefuseKeeping(entry);
            }
            entry = (u16)(entry + 2);
        }
        return;
    }

    u16 numbers = rd16(ring_record);
    if (rd8(at_pointer + 17 + numbers) & AILMENT_NOTHING_GOES) {
        RingRefuseAll();
        return;
    }
    u16 ring = (u16)((rd16(ring_kind) & 0x00FF) << 2);
    RingRefuseTable(ring, ring);
}

/*
 * @routine D9:FD2C RingRefuseMagic
 * WHAT IT DOES: Marks what cannot be chosen on the ring of magic.
 * HOW: The effect the character is under, in the first part of the actor's record, decides first: while power
 * is gathered or a spell runs all is refused, but a number over the head ($40) does not count. Then the
 * ailments are looked at as for the other rings.
 * WAITS: no.
 * Entry: the ring's place in the table. Exit: nothing.
 */
void RingRefuseMagic(u16 ring)
{
    enum { NUMBER_OVER_HEAD = 0x40, ANY_EFFECT = 0xE0 };
    u16 actor = (u16)(rd16(ring_record) - SECOND_PART);
    u8 effect = rd8(actor_effect + actor);

    if (effect != NUMBER_OVER_HEAD && (effect & ANY_EFFECT)) {
        RingRefuseForState();
        return;
    }
    RingRefuseByState(ring);
}

/*
 * @routine D9:FD46 RingRefuseByState
 * WHAT IT DOES: Marks what the character's ailments forbid to choose.
 * HOW: The word of ailments is kept at $1820 and compared with the ring's mask. If none forbids the ring,
 * only the weapons need a closer look.
 * WAITS: no.
 * Entry: the ring's place in the table. Exit: nothing.
 */
void RingRefuseByState(u16 ring)
{
    u16 numbers = rd16(ring_record);
    wr16(ring_scratch_word, rd16(at_pointer + 16 + numbers));
    u16 forbidding = rd16(ring_refusal_ailments + ring);

    if (forbidding & rd16(ring_scratch_word)) {
        RingRefuseForState();
        return;
    }
    if (rd8(ring_kind) == RING_WEAPONS) {
        RingRefuseWeapons();
    } else {
        RingRefuseNothing();
    }
}

/*
 * @routine D9:FD69 RingRefuseForState
 * WHAT IT DOES: Marks the entries of a ring that the ailments forbid.
 * HOW: Of the settings only some are refused, by the ailment; of any other ring all are.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingRefuseForState(void)
{
    if (rd8(ring_kind) == RING_SETTINGS) {
        RingRefuseSettings();
    } else {
        RingRefuseAll();
    }
}

/*
 * @routine D9:FD72 RingRefuseAll
 * WHAT IT DOES: Marks every entry of the ring as refused.
 * HOW: All sixteen words, whether there is an entry or not.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingRefuseAll(void)
{
    for (u16 entry = 0; entry < ENTRY_WORDS; entry = (u16)(entry + 2)) {
        RingRefuseEntry(entry);
    }
}

/*
 * @routine D9:FD82 RingRefuseWeapons
 * WHAT IT DOES: Marks the weapons that the character cannot take.
 * HOW: A weapon that somebody holds is refused while the byte at $1C of the holder's record is not 0, as it
 * is during a strike. While the Mana Magic works the boy can take nothing but the sword, and the others
 * anything but it. Original
 * bugs: the time of the same one of the two Mana Magic spells is asked for twice; and for the boy a kind of
 * weapon the party does not have takes an entry all the same, so that the marks after it are one too far.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingRefuseWeapons(void)
{
    enum { SWORD = 1, BOY = 0, HOLDER = 0xC0 };
    u16 entry = 0;

    for (u16 kind = 0; kind < WEAPON_KINDS; kind++) {
        bool refused = false;

        if (rd8(mana_magic_timers) != 0 && rd8(mana_magic_timers) != 0) {
            if (rd8(ring_character) == BOY) {
                refused = kind != SWORD;
            } else if (kind == SWORD) {
                if (rd8(weapon_kinds_owned + kind) == NOTHING) {
                    continue;
                }
                refused = true;
            }
        }
        if (!refused) {
            u8 weapon = rd8(weapon_kinds_owned + kind);
            if (weapon == NOTHING) {
                continue;
            }
            u16 holder = weapon & HOLDER;       /* $40, $80, $C0: records $200 bytes apart */
            if (holder != 0) {
                refused = rd8(object_deed + (u16)((holder * 4 - 0x0100) * 2)) != 0;
            }
        }
        if (refused) {
            RingRefuseKeeping(entry);
        }
        entry = (u16)(entry + 2);
    }
}

/*
 * @routine D9:FDE4 RingRefuseSettings
 * WHAT IT DOES: Marks the settings that the character's ailments forbid.
 * HOW: Each of the seven has a mask of ailments of its own.
 * WAITS: no.
 * Entry: nothing; the ailments are at $1820. Exit: nothing.
 */
void RingRefuseSettings(void)
{
    enum { SETTINGS_END = 7 * 2 };

    for (u16 entry = 0; entry < SETTINGS_END; entry = (u16)(entry + 2)) {
        u16 forbidding = rd16(setting_refusal_ailments + entry);
        if (forbidding & rd16(ring_scratch_word)) {
            RingRefuseEntry(entry);
        }
    }
    RingRefuseNothing();
}

/*
 * @routine D9:FDFC RingRefuseNothing
 * WHAT IT DOES: Nothing: on the rings of armor everything can be chosen.
 * HOW: A return, which other ways end in too.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingRefuseNothing(void)
{
}

/*
 * @routine D9:FDFD RingRefuseKeeping
 * WHAT IT DOES: Marks one entry as refused for a loop that needs its registers again.
 * HOW: Saves them round the call.
 * WAITS: no.
 * Entry: twice the entry's number. Exit: nothing.
 */
void RingRefuseKeeping(u16 entry)
{
    RingRefuseEntry(entry);
}

/*
 * @routine D9:FE08 RingRefuseEntry
 * WHAT IT DOES: Marks one entry of the ring as one that cannot be chosen.
 * HOW: Bit 14 of its word at $18A0, which makes its icon grey too.
 * WAITS: no.
 * Entry: twice the entry's number. Exit: nothing.
 */
void RingRefuseEntry(u16 entry)
{
    enum { NOT_ALLOWED = 0x4000 };

    set16(ring_entry_marks + entry, NOT_ALLOWED);
}
