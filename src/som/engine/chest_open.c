/* A character opens a chest an enemy left: the lock, and what the chest gives. The Japanese version has
   this code in the bank of the fighting rules. */
#include "som.h"

#if !JP

/*
 * @routine C8:E0B0 StatusChestOpen
 * WHAT IT DOES: A character lays hands on a chest: either the trap is off and the chest gives what it holds,
 * or a message names the trap.
 * HOW: The opener is marked as acting on a chest and stands still for 2 turns, and the chest's number is
 * noted as the one who hit him. The drop table has 5 bytes a chest number, with the lock's difficulty in the
 * high half of the first byte. The trap is off if the chest's $E184 is not 0, if the difficulty times 8 is
 * below the opener's agility, or else once in two times.
 * WAITS: no.
 * Entry: the record offsets of the opener and of the chest. Exit: nothing.
 */
void StatusChestOpen(u16 opener, u16 chest)
{
    enum { DOWN = 0x01, AT_CHEST = 0x06, DROP_SIZE = 5 };

    wr16(rules_first, opener);
    wr16(rules_second, chest);
    set8(actor_condition_now + opener, DOWN);
    wr8(actor_ailment_timers + 2 + opener, 2);
    set8(actor_marks + opener, AT_CHEST);
    wr8(actor_attacker + opener, rd8(rules_second + 1) >> 1);

    bool gives = rd8(object_hit_points_most + chest) != 0;
    wr8(WRMPYA, rd8(actor_drop_number + chest));
    wr8(WRMPYB, DROP_SIZE);
    u16 drop = rd16(RDMPYL);
    if (!gives) {
        u8 difficulty = (rd8(drop_lock_and_trap + drop) & 0xF0) >> 1;
        gives = difficulty < rd8(actor_agility + opener);
    }
    if (!gives) {
        gives = (StatusRandomByteFar() & 1) != 0;
    }

    if (gives) {
        chest = rd16(rules_second);
        wr8(actor_chest_outcome + chest, 0);
        wr8(object_hit_points + 1 + chest, 0xFF);
        StatusChestGive(drop);
    } else {
        TextSayTrapName();
    }
    StatusChestReturn();
}

/*
 * @routine C8:E128 StatusChestReturn
 * WHAT IT DOES: The common way out of the two chest rules.
 * HOW: The original pulls the flags, the data bank and the direct page that the routine jumping here had
 * saved. Nothing of that is left in the C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusChestReturn(void)
{
}

/*
 * @routine C8:E12C StatusChestGive
 * WHAT IT DOES: Gives the party what the chest holds: money, a thing for the bag or a weapon's orb.
 * HOW: The second byte of the drop record has a chance of 0 to 7 in 64 (bits 3 to 5) and a kind (bits 6
 * and 7). A random number picks the record's first or second thing, and the kind says which of the two are
 * money. A number of $80 or more is a weapon's orb: it is noted in the chest's record with result 8, unless
 * the weapon has all the orbs it may have now, when thing $40 is given instead. If the bag has no room, a
 * message says so. A bug: the routine for the money pays instead of adding when X's low byte is $37, and X is
 * still the drop record's offset here, so that money from record 11 is taken from the party.
 * WAITS: no.
 * Entry: the drop record's offset. Exit: nothing.
 */
void StatusChestGive(u16 drop)
{
    enum { KIND = 0xC0, BOTH_MONEY = 0, BOTH_THINGS = 0x40, FIRST_MONEY = 0x80, SECOND_MONEY = 0xC0 };
    enum { ORB = 0x80, IN_PLACE_OF_ORB = 0x40, GOT_ORB = 8, FIRST_THING_NAME = 0x48 };

    u8 rule = rd8(drop_rule + drop);
    wr8(rules_scratch_fifth, rule);
    wr8(rules_scratch, (rule & 0x38) >> 3);
    u8 roll = StatusRandomByteFar() & 0x3F;
    bool first = roll >= rd8(rules_scratch);
    u8 kind = rd8(rules_scratch_fifth) & KIND;
    u8 thing = first ? rd8(drop_first + drop) : rd8(drop_second + drop);

    if (kind == BOTH_MONEY || (kind != BOTH_THINGS && kind == (first ? FIRST_MONEY : SECOND_MONEY))) {
        StatusMoneyChange(thing, LO(drop));
        TextSayMoneyInside(thing);
        return;
    }

    wr8(rules_scratch, thing);
    if (thing & ORB) {
        u16 chest = rd16(rules_second);
        u8 weapon = (u8)(thing - ORB);
        wr8(actor_drop_weapon + chest, weapon);
        wr8(rules_scratch_second, rd8(event_flags + 192 + weapon));
        u8 orbs = (u8)(rd8(event_flags + 184 + weapon) + 1);
        if (orbs < rd8(rules_scratch_second)) {
            wr8(actor_chest_outcome + chest, GOT_ORB);
            return;
        }
        thing = IN_PLACE_OF_ORB;
        wr8(rules_scratch, thing);
    }

    (void)SaveBagAddDoor(thing);
    bool no_room = rd8(event_flags + 15) != 0;
    wr8(rules_scratch_second, (u8)(rd8(rules_scratch) + FIRST_THING_NAME));
    if (no_room) {
        TextSayThingNoRoom();
    } else {
        TextSayThingFound();
    }
}

#endif
