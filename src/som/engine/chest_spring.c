/* What the trap of an opened chest does. The Japanese version has this code in the bank of the fighting
   rules. */
#include "som.h"

#if !JP

/*
 * @routine C8:E1ED StatusChestSpring
 * WHAT IT DOES: The end of a chest being opened: the chest's trap, or its orb, works on the character who
 * opened it.
 * HOW: The opener is the one of the three characters with bit 2 of $E1FB set; with none marked, the one
 * given. His old damage and the two bits of a fall are cleared, the strength that ailments get their time
 * from is twice his level, and a jump table by the chest's $E1C8 does the rest. The new ailments are then
 * put into force.
 * WAITS: as the event for an orb does.
 * Entry: the record offsets of the opener and of the chest. Exit: nothing.
 */
void StatusChestSpring(u16 opener, u16 chest)
{
    enum { AT_CHEST = 0x04, FALL_BITS = 0x03 };

    chest = StatusTakePairFar(chest, opener).y;
    wr8(rules_scratch, 3);
    wr16(chest_member, 0);
    do {
        u16 member = rd16(chest_member);
        if (rd8(actor_marks + member) & AT_CHEST) {
            wr8(rules_second_number, rd8(chest_member + 1) >> 1);
            wr16(rules_second, member);
            break;
        }
        (void)inc8(chest_member + 1);
        (void)inc8(chest_member + 1);
    } while (dec8(rules_scratch) != 0);

    opener = rd16(rules_second);
    wr8(actor_killer + opener, rd8(rules_first_number));
    clear8(actor_condition_now + opener, FALL_BITS);
    wr8(actor_damage + opener, 0);
    wr8(actor_damage + 1 + opener, 0);
    wr8(object_hit_by + opener, 0);
    clear8(actor_marks + opener, AT_CHEST);
    wr16(rules_strength, (u8)(rd16(actor_level + opener) << 1));
    StatusChestTrapTable((u8)(rd8(actor_chest_outcome + chest) << 1), chest);
    (void)StatusAilmentsEnforce(rd16(rules_second), chest);
    StatusChestReturn();
}

/*
 * @routine C8:E26B StatusTrapNone
 * WHAT IT DOES: Nothing: the chests whose trap does no harm of its own.
 * HOW: An empty entry of the trap table (numbers 0 and 7).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusTrapNone(void)
{
}

/*
 * @routine C8:E26C StatusTrapGas
 * WHAT IT DOES: The gas trap: gives the opener one of three ailments.
 * HOW: The high byte of a random byte times 3 is 0 to 2 and picks a word of ailment bits from a table.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusTrapGas(void)
{
    wr8(WRMPYA, StatusRandomByteFar());
    wr8(WRMPYB, 3);
    u8 pick = rd8(RDMPYH);
    u16 ailment = rd16(trap_gas_ailments + (u8)(pick << 1));
    set16(actor_condition_now + rd16(rules_second), ailment);
}

/*
 * @routine C8:E29C StatusTrapHurt
 * WHAT IT DOES: The two traps that do damage (numbers 2 and 4 of the table).
 * HOW: The opener's level plus 1 to 8, as damage still to be taken.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusTrapHurt(void)
{
    u16 opener = rd16(rules_second);
    u16 damage = StatusRandomByteFar() & 7;
    damage = (u16)(damage + rd16(actor_level + opener)) & 0xFF;
    wr16(actor_damage + opener, (u16)(damage + 1));
}

/*
 * @routine C8:E2B5 StatusTrapPoison
 * WHAT IT DOES: The poison trap: poisons the opener.
 * HOW: Sets ailment bit 13.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusTrapPoison(void)
{
    set8(actor_condition_now + 1 + rd16(rules_second), 0x20);
}

/*
 * @routine C8:E2C0 StatusTrapStone
 * WHAT IT DOES: The stone trap: petrifies the opener.
 * HOW: Sets ailment bit 6.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusTrapStone(void)
{
    set8(actor_condition_now + rd16(rules_second), 0x40);
}

/*
 * @routine C8:E2CB StatusTrapDoom
 * WHAT IT DOES: The doom trap: kills the opener once in eight times, else leaves one hit point and the
 * message that he is still alive.
 * HOW: Death is damage as great as the hit points left, with any healing forgotten.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusTrapDoom(void)
{
    enum { PARTY_CHANGED = 0x40 };

    u16 opener = rd16(rules_second);
    if ((StatusRandomByteFar() & 7) == 0) {
        wr16(actor_damage + opener, rd16(object_hit_points + opener));
        wr16(actor_healing + opener, 0);
        return;
    }
    wr8(object_hit_points + opener, 1);
    wr8(object_hit_points + 1 + opener, 0);
    set8(rules_flags, PARTY_CHANGED);
    TextSayStillAlive();
}

/*
 * @routine C8:E2F6 StatusChestShowOrb
 * WHAT IT DOES: The chest held a weapon's orb: starts the event that gives it.
 * HOW: The events for the eight weapons start at $500.
 * WAITS: as the event does.
 * Entry: the chest's record offset. Exit: nothing.
 */
void StatusChestShowOrb(u16 chest)
{
    (void)EventDoorStart(W(5, rd8(actor_drop_weapon + chest)), LO(chest));
}

#endif
