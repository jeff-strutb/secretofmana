/* actor_death.c: the end of an actor: the reward for it, and what it leaves behind. */
#include "menu/actor_death.h"

#include "data/data.h"
#include "engine/ailments.h"
#include "engine/objects.h"
#include "menu/actor_growth.h"
#include "menu/battle_messages.h"
#include "menu/party_records.h"
#include "menu/status_random.h"
#include "plus/plus.h"

enum {
    FIGHTERS = HEROES + ENEMIES,
    KIND_FIRST_CHEST = 0xF9,    /* Actor.kind of the chests that enemies become */
    CHANCE_ALWAYS = 0x40,       /* Actor.chest_chance: it leaves a chest in any case */
    CHANCE_POINTS = 0x80        /* the chest has hit points */
};

/* The trap in a chest, a place in chest_trap_table: up to level 9 one of the first three, above that worse with the level.
   Levels are one less than shown. */
static u8 choose_trap(const Actor *who)
{
    int trap = StatusRandomBelow(3);

    if (who->level >= 36) {
        trap = StatusRandom() < 0x20 ? 7 : 6;
    } else if (who->level >= 30) {
        trap = 5;
    } else if (who->level >= 25) {
        trap = 4;
    } else if (who->level >= 15) {
        trap = 3;
    } else if (who->level >= 10) {
        trap = 2;
    }
    return data.chest_trap_table[trap];
}

/* The beaten enemy becomes a chest. */
static void leave_chest(Actor *who, u8 chance)
{
    if (chance & CHANCE_POINTS) {
        who->hit_points = 0xFF;             /* the original counts the low byte down from 0 */
    }
    who->hit_points_most = 0;               /* its trap has not been noticed yet */
    who->shields = SHIELD_CHEST;
    who->magic = 0;
    who->chest_outcome = who->chest_effect != 0 ? (u8)(who->chest_effect - 1) : choose_trap(who);
    who->drop_number = who->name;
    who->chest_thing = 0;
    who->level = 0;
}

/*
 * @routine C0:4247 StatusEnemyReward
 * WHAT IT DOES: Gives the reward for an enemy, if a hero beat it, and settles whether it leaves a chest.
 * HOW: For a hero there is no reward: a spell thrown back by a wall can beat one. A great enemy or a special one leaves nothing. Any
 * other is dead now and takes the kind of a chest; the chest stays by its chance in 64, in a "New Game +" in 32 if the player likes.
 */
static void StatusEnemyReward(Actor *who)
{
    if (who->marks & MARK_HERO) {
        return;
    }
    if (who->killer < HEROES) {
        StatusSkillForAll(who, &g.actors[who->killer]);
        StatusExperienceForAll(who);
        StatusMoneyFromEnemy(who);
    }
    if (who->marks & (MARK_BOSS | MARK_SPECIAL)) {
        return;
    }

    who->condition = AILMENT_DEAD;
    who->kind = (u8)(KIND_FIRST_CHEST + who->chest_kind);
    who->weapon_in_hand = 0;
    who->changes |= CHANGED_ALL;
    StatusAilmentsEnforce(who);

    int needed = (StatusRandom() & (plus(PLUS_CHEST_RARITY_ADJUSTMENT) ? 0x1F : 0x3F)) + 1;
    u8 chance = who->chest_chance;
    if ((chance & CHANCE_ALWAYS) || (chance & 0x3F) >= needed) {
        leave_chest(who, chance);
    }
}

/*
 * @routine C0:4315 StatusForgetActor
 * WHAT IT DOES: Makes all six fighters forget a dead one as their target or as the one who beats them.
 * HOW: A mistake of the original: where the dead one was the last attacker, that is left as it is, and the note of who
 * gets the reward is cleared in its place.
 */
static void StatusForgetActor(const Actor *dead)
{
    u8 number = (u8)actor_number(dead);

    for (int i = 0; i < FIGHTERS; i++) {
        Actor *a = &g.actors[i];

        for (int target = 0; target < COUNT(a->turn_targets); target++) {
            if (a->turn_targets[target] == number) {
                a->turn_targets[target] = ACTOR_NOBODY;
            }
        }
        if (a->killer == number) {
            a->killer = KILLER_NONE;
        }
        if (a->attacker == number) {
            a->killer = ACTOR_NOBODY;
        }
    }
}

/*
 * @routine C0:4203 StatusActorDies
 * WHAT IT DOES: What follows when an actor has lost its last hit point.
 * HOW: The magic on it goes and nobody aims at it any more. An ordinary one gets on to the reward. With a great enemy the
 * fight is over: the heroes lose all ailments but death and being tiny and are seen again, the messages that wait are dropped, and the
 * reward comes when its end has run.
 */
void StatusActorDies(Actor *who)
{
    who->shields = 0;
    who->magic = 0;
    StatusForgetActor(who);
    if (!(who->marks & MARK_BOSS)) {
        StatusEnemyReward(who);
        return;
    }
    g.fight_over = true;
    for (int i = 0; i < HEROES; i++) {
        g.actors[i].condition &= AILMENT_DEAD | AILMENT_TINY;
        g.actors[i].look_flags &= (u8)~OBJECT_HIDDEN;
    }
    who->condition = AILMENT_DEAD;
    TextQueueReset();
}

/*
 * @routine C0:4177 StatusEnemyBeaten
 * WHAT IT DOES: Deals with a beaten enemy when its own code asks for it: the messages that wait are dropped, the reward is
 * given, the fight is no longer ending, and the blows the heroes were dealt are forgotten.
 */
void StatusEnemyBeaten(Actor *who)
{
    TextQueueReset();
    StatusEnemyReward(who);
    g.fight_over = false;
    for (int i = 0; i < HEROES; i++) {
        g.actors[i].hit_by = 0;
    }
}
