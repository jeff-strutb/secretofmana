/* chest_spring.c: what the trap of an opened chest does. */
#include "engine/chests.h"

#include "engine/ailments.h"
#include "engine/events.h"
#include "menu/battle_messages.h"
#include "menu/status_random.h"

/* Actor.chest_outcome */
enum {
    OUTCOME_NOTHING, OUTCOME_GAS, OUTCOME_ARROW, OUTCOME_POISON, OUTCOME_BLAST, OUTCOME_STONE, OUTCOME_DOOM, OUTCOME_NO_TRAP,
    OUTCOME_ORB
};

static void show_orb(const Actor *chest)
{
    enum { FIRST_ORB_EVENT = 0x500 };   /* eight events, one for each kind of weapon */

    EventStart((u16)(FIRST_ORB_EVENT + chest->drop_weapon));
}

/*
 * @routine C8:E26C StatusTrapGas
 * @routine_jp C0:55FD EnemyChestTrapRiotGas
 * WHAT IT DOES: Gives the opener one of three ailments.
 */
static void StatusTrapGas(Actor *opener)
{
    opener->condition |= data.trap_gas_ailments[StatusRandom() * 3 >> 8];
}

/*
 * @routine C8:E29C StatusTrapHurt
 * @routine_jp C0:562C EnemyChestTrapHurt
 * WHAT IT DOES: Two traps do damage: the opener's level and 1 to 8 more.
 */
static void StatusTrapHurt(Actor *opener)
{
    opener->damage = (u16)((u8)((StatusRandom() & 7) + opener->level) + 1);
}

/*
 * @routine C8:E2CB StatusTrapDoom
 * @routine_jp C0:565A EnemyChestTrapDoom
 * WHAT IT DOES: Kills the opener in one case of eight; else he is left with one hit point and the message that he is still alive.
 */
static void StatusTrapDoom(Actor *opener)
{
    if ((StatusRandom() & 7) == 0) {
        opener->damage = opener->hit_points;
        opener->healing = 0;
        return;
    }
    opener->hit_points = 1;
    g.party_changed = true;
    TextSayStillAlive();
}

/*
 * @routine C8:E2B5 StatusTrapPoison
 * @routine_jp C0:5644 EnemyChestTrapPoison
 * @routine C8:E2C0 StatusTrapStone
 * @routine_jp C0:564F EnemyChestTrapStone
 * @routine C8:E2F6 StatusChestShowOrb
 * @routine_jp C0:5683 EnemyChestShowOrb
 * WHAT IT DOES: What comes of the opening, by chest_outcome. The poison and the stone give their ailment; an orb has an event that
 * shows it.
 */
static void chest_works(Actor *opener, const Actor *chest)
{
    switch (chest->chest_outcome) {
    case OUTCOME_NOTHING:
    case OUTCOME_NO_TRAP:
        break;
    case OUTCOME_GAS:
        StatusTrapGas(opener);
        break;
    case OUTCOME_ARROW:
    case OUTCOME_BLAST:
        StatusTrapHurt(opener);
        break;
    case OUTCOME_POISON:
        opener->condition |= AILMENT_POISONED;
        break;
    case OUTCOME_STONE:
        opener->condition |= AILMENT_PETRIFIED;
        break;
    case OUTCOME_DOOM:
        StatusTrapDoom(opener);
        break;
    case OUTCOME_ORB:
        show_orb(chest);
        break;
    }
}

/* The same when no hero is at the chest any more. The original works on a record that is nobody's then. What is left of it are the random
   numbers, the orb's event, and the message that somebody is still alive. */
static void chest_works_on_nobody(const Actor *chest)
{
    switch (chest->chest_outcome) {
    case OUTCOME_NOTHING:
    case OUTCOME_NO_TRAP:
    case OUTCOME_POISON:
    case OUTCOME_STONE:
        break;
    case OUTCOME_GAS:
    case OUTCOME_ARROW:
    case OUTCOME_BLAST:
        StatusRandom();
        break;
    case OUTCOME_DOOM:
        if ((StatusRandom() & 7) != 0) {
            g.party_changed = true;
            TextSayStillAlive();
        }
        break;
    case OUTCOME_ORB:
        show_orb(chest);
        break;
    }
}

/* The first hero who is marked as being at a chest; without one, the one given. */
static Actor *who_opened(Actor *given)
{
    for (int i = 0; i < HEROES; i++)
        if (g.actors[i].marks & MARK_AT_CHEST)
            return &g.actors[i];
    return given;
}

/*
 * @routine C8:E1ED StatusChestSpring
 * @routine_jp C0:557F EnemyChestSpring
 * WHAT IT DOES: The end of the opening of a chest: its trap or its orb works on the hero who opened it.
 * HOW: What damage he had still to take is forgotten, and that he had fallen. New ailments last by twice his level.
 */
void StatusChestSpring(Actor *opener, Actor *chest)
{
    opener = who_opened(opener);
    if (opener == NULL) {
        chest_works_on_nobody(chest);
        return;
    }

    opener->killer = (u8)actor_number(chest);
    opener->condition &= (u16)~AILMENTS_DOWN;
    opener->damage = 0;
    opener->hit_by = 0;
    opener->marks &= (u8)~MARK_AT_CHEST;
    g.rules_strength = (u8)(opener->level << 1);
    chest_works(opener, chest);
    StatusAilmentsEnforce(opener);
}
