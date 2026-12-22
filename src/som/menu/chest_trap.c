/* What a chest left by an enemy holds, and what its trap does (Japanese version;
   the American one has this code in another bank). */
#include "som.h"

#if JP

/*
 * @routine_jp C0:54C1 EnemyChestReturn
 * WHAT IT DOES: The common way out of the chest routines.
 * HOW: The original pulls the flags, the data bank and the direct page that the
 * routine jumping here had saved. Nothing of that is left in the C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChestReturn(void)
{
}

/*
 * @routine_jp C0:54C5 EnemyChestGive
 * WHAT IT DOES: Gives the party what the chest holds: money, a thing for the
 * bag or a weapon's orb.
 * HOW: A byte of the drop record has a chance of 0 to 7 in 64 (bits 3 to 5) and
 * a kind (bits 6 and 7). A random number picks the record's first or second
 * thing, and the kind says which of the two are money. A number of $80 or more
 * is a weapon's orb: it is noted in the actor's record with result 8, unless
 * the weapon has all the orbs it may have now, when thing $40 is given instead.
 * If the bag has no room, a message says so.
 * WAITS: no.
 * Entry: offset of the drop record. Exit: nothing.
 */
void EnemyChestGive(u16 record)
{
    enum { KIND = 0xC0, FIRST_IS_MONEY = 0x80, SECOND_IS_MONEY = 0xC0, IN_PLACE_OF_ORB = 0x40, GOT_ORB = 8 };

    u8 rule = rd8(drop_rule + record);
    wr8(rules_new_conditions, rule);
    wr8(rules_scratch, (u8)((rule & 0x38) >> 3));
    u8 roll = (u8)(StatusRandom() & 0x3F);
    bool first = roll >= rd8(rules_scratch);
    u8 kind = rd8(rules_new_conditions) & KIND;
    u8 thing = first ? rd8(drop_first + record) : rd8(drop_second + record);

    if (kind == 0 || (kind == FIRST_IS_MONEY && first) || (kind == SECOND_IS_MONEY && !first)) {
        StatusMoneyChange(thing, (u8)record);
        TextSayMoneyInside(thing);
        return;
    }

    wr8(rules_scratch, thing);
    if (thing >= 0x80) {
        u16 actor = rd16(rules_second);
        u8 weapon = (u8)(thing - 0x80);
        wr8(actor_money + 1 + actor, weapon);
        wr8(rules_scratch_second, rd8(weapon_orbs_most + weapon));
        u8 orbs = (u8)(rd8(weapon_orbs + weapon) + 1);
        if (orbs < rd8(rules_scratch_second)) {
            wr8(actor_money + actor, GOT_ORB);
            return;
        }
        thing = IN_PLACE_OF_ORB;
        wr8(rules_scratch, thing);
    }

    (void)SaveBagAddDoor(thing);
    bool no_room = rd8(pack_or_money_refusal) != 0;
    wr8(rules_scratch_second, (u8)(rd8(rules_scratch) + 0x48));
    if (no_room) {
        TextSayThingNoRoom();
    } else {
        TextSayThingFound();
    }
}

/*
 * @routine_jp C0:557F EnemyChestSpring
 * WHAT IT DOES: The end of a chest being opened: the chest's trap, or its orb,
 * works on the character who opened it.
 * HOW: The opener is the one of the three characters with bit 2 of $E1FB set;
 * with none marked, the one given. The old damage and the two low status bits
 * are cleared, the trap's strength is twice the chest's level, and a jump table
 * indexed by the chest's $E1C8 does the rest. The new ailments are then put
 * into force.
 * WAITS: no.
 * Entry: the opener's and the chest's record offsets. Exit: nothing.
 */
void EnemyChestSpring(u16 opener, u16 chest)
{
    struct r_a16_x16_y16 pair = StatusTakePair(chest, opener);
    chest = pair.y;

    wr8(rules_scratch, 3);
    wr16(rules_seed, 0);
    for (;;) {
        u16 member = rd16(rules_seed);
        if (rd8(actor_marks + member) & 4) {
            wr8(rules_second_number, rd8(rules_seed + 1) >> 1);
            wr16(rules_second, member);
            break;
        }
        inc8(rules_seed + 1);
        inc8(rules_seed + 1);
        if (dec8(rules_scratch) == 0) {
            break;
        }
    }

    opener = rd16(rules_second);
    wr8(actor_killer + opener, rd8(rules_first_number));
    clear8(actor_condition_now + opener, 3);
    wr8(actor_damage + opener, 0);
    wr8(actor_damage + 1 + opener, 0);
    wr8(menu_actor_hit_by + opener, 0);
    clear8(actor_marks + opener, 4);
    wr16(blow_strength_kept, (u16)((rd16(actor_level + opener) << 1) & 0xFF));
    EnemyChestTrapTable((u8)(rd8(actor_money + chest) << 1), chest);
    (void)StatusAilmentsEnforce(rd16(rules_second), chest);
    EnemyChestReturn();
}

/*
 * @routine_jp C0:55FC EnemyChestTrapNone
 * WHAT IT DOES: Nothing: the chests whose trap does no harm of its own.
 * HOW: An empty entry of the trap table (numbers 0 and 7).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChestTrapNone(void)
{
}

/*
 * @routine_jp C0:55FD EnemyChestTrapRiotGas
 * WHAT IT DOES: Riot gas: gives the opener one of three ailments.
 * HOW: A random byte times 3, of which the high byte is 0 to 2, picks a word of
 * status bits from a table.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChestTrapRiotGas(void)
{
    wr8(WRMPYA, (u8)StatusRandom());
    wr8(WRMPYB, 3);
    u8 pick = rd8(RDMPYH);
    u16 ailment = rd16(riot_gas_ailments + (u8)(pick << 1));
    u16 opener = rd16(rules_second);
    ailment |= rd16(actor_condition_now + opener);
    wr16(actor_condition_now + opener, ailment);
}

/*
 * @routine_jp C0:562C EnemyChestTrapHurt
 * WHAT IT DOES: The punching glove and the bomb: damage.
 * HOW: The opener's level plus 1 to 8, as damage still to be taken.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChestTrapHurt(void)
{
    u16 opener = rd16(rules_second);
    u16 roll = StatusRandom() & 7;
    u16 damage = (u16)(((roll + rd16(actor_level + opener)) & 0xFF) + 1);
    wr16(actor_damage + opener, damage);
}

/*
 * @routine_jp C0:5644 EnemyChestTrapPoison
 * WHAT IT DOES: The poison needles: poisons the opener.
 * HOW: Sets status bit 13.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChestTrapPoison(void)
{
    set8(actor_condition_now + 1 + rd16(rules_second), 0x20);
}

/*
 * @routine_jp C0:564F EnemyChestTrapStone
 * WHAT IT DOES: The stone trap: petrifies the opener.
 * HOW: Sets status bit 6.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChestTrapStone(void)
{
    set8(actor_condition_now + rd16(rules_second), 0x40);
}

/*
 * @routine_jp C0:565A EnemyChestTrapDoom
 * WHAT IT DOES: The doom trap: kills the opener once in eight times, else
 * leaves one hit point and the message that he is still alive.
 * HOW: Death is damage as great as the hit points left.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyChestTrapDoom(void)
{
    u16 opener = rd16(rules_second);
    if ((StatusRandom() & 7) == 0) {
        wr16(actor_damage + opener, rd16(object_hit_points + opener));
        wr16(actor_healing + opener, 0);
        return;
    }
    wr8(object_hit_points + opener, 1);
    wr8(object_hit_points + 1 + opener, 0);
    set8(rules_flags, 0x40);
    TextSayStillAlive();
}

/*
 * @routine_jp C0:5683 EnemyChestShowOrb
 * WHAT IT DOES: The chest held a weapon's orb: starts the event that gives it.
 * HOW: Calls the routine at C1:8000 with 5 in the high byte and the weapon's
 * number in the low one.
 * WAITS: no.
 * Entry: the chest's record offset. Exit: nothing.
 */
void EnemyChestShowOrb(u16 chest)
{
    (void)EventDoorStart(W(5, rd8(actor_money + 1 + chest)), (u8)chest);
}

#endif
