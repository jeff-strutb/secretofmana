/* chest_open.c: a hero opens a chest that an enemy left: the lock, and what the chest gives. */
#include "engine/chests.h"

#include "menu/bag_add.h"
#include "menu/battle_messages.h"
#include "menu/status_money.h"
#include "menu/status_random.h"
#include "plus/plus.h"

enum { ORB = 0x80 };                    /* a thing from here on is the orb of a weapon */
enum { OUTCOME_NOTHING = 0, OUTCOME_ORB = 8 };                      /* chest_outcome, as chest_spring.c has them all */
enum { THING_NAMES = 0x48 };            /* where the names of these things begin among all names */

/* Which of the two things in the record are money. */
static bool is_money(const DropRecord *drop, bool first)
{
    switch (drop->rule >> 6) {
    case 0:
        return true;
    case 2:
        return first;
    case 3:
        return !first;
    default:
        return false;
    }
}

/* The orb is kept in the chest for the end of the opening. False: the weapon has all the orbs it may have now. */
static bool leave_orb(Actor *chest, u8 weapon)
{
    chest->drop_weapon = weapon;
    if ((u8)(g.event_flags[FLAG_WEAPON_ORBS + weapon] + 1) >= g.event_flags[FLAG_WEAPON_ORBS_MOST + weapon])
        return false;
    chest->chest_outcome = OUTCOME_ORB;
    return true;
}

/* "New Game +": the chest closes again with the thing in it, and lets itself be pushed out of the way. */
static void keep_thing(Actor *opener, Actor *chest, u8 thing)
{
    opener->condition &= (u16)~AILMENTS_DOWN;
    opener->marks &= (u8)~MARK_AT_CHEST;
    chest->can_be_pushed = true;
    chest->turn_targets[0] = ACTOR_NOBODY;
    chest->level = 0;
    chest->chest_thing = thing;
}

/* A thing for the bag. */
static void give_thing(Actor *opener, Actor *chest, u8 thing)
{
    SaveBagAdd(thing);
    if (g.event_flags[FLAG_PACK_OR_MONEY_REFUSAL] == PACK_TOOK_IT) {
        TextSayThingFound(thing + THING_NAMES);
        return;
    }
    TextSayThingNoRoom(thing + THING_NAMES);
    if (plus(PLUS_DONT_DESPAWN_CHESTS_WHEN_FULL))
        keep_thing(opener, chest, thing);
}

/*
 * @routine C8:E12C StatusChestGive
 * @routine_jp C0:54C5 EnemyChestGive
 * WHAT IT DOES: Gives the party what the chest holds: money, a thing for the bag or the orb of a weapon.
 * HOW: The record has two things. The second one comes in 0 to 7 of 64 cases ("New Game +": of 32, as the player likes). In place of an
 * orb too many there is an item. When the bag has no room, a message says so. The original would take money out of record 11 from the
 * party instead of giving it; that record holds no money in either version.
 */
static void StatusChestGive(Actor *opener, Actor *chest, const DropRecord *drop)
{
    bool first = (StatusRandom() & (plus(PLUS_CHEST_RARITY_ADJUSTMENT) ? 0x1F : 0x3F)) >= (drop->rule >> 3 & 7);
    u8 thing = first ? drop->first : drop->second;

    if (is_money(drop, first)) {
        StatusMoneyAdd(thing);
        TextSayMoneyInside(thing);
        return;
    }
    if (thing >= ORB) {
        if (leave_orb(chest, thing - ORB))
            return;
        thing = GIVE_ITEM;
    }
    give_thing(opener, chest, thing);
}

/*
 * @routine C8:E0B0 StatusChestOpen
 * WHAT IT DOES: A hero lays hands on a chest: it gives what it holds, or a message names the trap that is on it.
 * HOW: He stands still for two turns. The trap is off when a spell has noticed it (hit_points_most), when eight times the difficulty
 * of the lock is below his agility, or else in one case of two. The Japanese version has this in the routine at C0:54E7.
 */
void StatusChestOpen(Actor *opener, Actor *chest)
{
    const DropRecord *drop = &data.drops[chest->drop_number];

    opener->condition |= AILMENT_FLINCHES;
    opener->ailment_timers[TIMER_DOWN] = 2;
    opener->marks |= MARK_ACTED_ON | MARK_AT_CHEST;
    opener->attacker = (u8)actor_number(chest);

    if (chest->chest_thing != 0) {
        chest->chest_outcome = OUTCOME_NOTHING;
        chest->hit_points |= 0xFF00;
        give_thing(opener, chest, chest->chest_thing);
    } else if (chest->hit_points_most != 0 || drop->lock * 8 < opener->agility || (StatusRandom() & 1)) {
        chest->chest_outcome = OUTCOME_NOTHING;
        chest->hit_points |= 0xFF00;
        StatusChestGive(opener, chest, drop);
    } else {
        TextSayTrapName(chest);
    }
}
