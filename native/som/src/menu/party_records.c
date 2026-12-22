/* party_records.c: the three heroes' records: joining, new weapons, and what fighting left in them; money from enemies. */
#include "menu/party_records.h"

#include <stddef.h>
#include <string.h>

#include "data/data.h"
#include "menu/actor_abilities.h"
#include "menu/actor_acts.h"
#include "menu/actor_values.h"
#include "menu/bag_add.h"
#include "menu/status_money.h"

enum {
    NAME_HERO = 0x80,           /* Actor.name and Actor.kind of the first hero */
    WEAPON_LEVELS = 9,          /* data.weapons has nine for each of the eight kinds, by how far they are forged */
    /* the ailments in which the weapon is not seen */
    AILMENTS_HIDE_WEAPON = AILMENT_DEAD | AILMENT_ON_FIRE | AILMENT_BARREL | AILMENT_TINY | AILMENT_BALLOON
                           | AILMENT_PETRIFIED | AILMENT_FROZEN
};

static void update_all(void)
{
    for (int i = 0; i < HEROES; i++) {
        StatusActorUpdate(&g.actors[i]);
    }
}

/*
 * @routine C0:44F0 StatusMoneyFromEnemy
 * WHAT IT DOES: Gives the party the money of a beaten enemy.
 */
void StatusMoneyFromEnemy(const Actor *enemy)
{
    g.party_money = StatusCapSum(g.party_money + enemy->money);
}

/*
 * @routine C0:4C28 StatusPartyClear
 * WHAT IT DOES: Clears what waits in the heroes' records and the Mana Magic, notes the controller setups as the chosen ones
 * and works all values out anew. A dead hero lies down again.
 * HOW: The original clears the two Mana Magic timers once for each hero, and a record further on each time. The second time it
 * hits the way back that is kept for later: the looks of its third place and the way across of its fourth. The third time
 * it is a byte pair in a missile that nothing reads.
 */
void StatusPartyClear(void)
{
    for (int i = 0; i < HEROES; i++) {
        Actor *who = &g.actors[i];

        who->damage = 0;
        who->healing = 0;
        who->magic_loss = 0;
        who->magic_gain = 0;
        who->weapon_magic_left = 0;
        who->show_number = 0;
        who->act = ACT_NONE;
        who->attacker = ACTOR_NOBODY;
    }
    g.mana_magic_timers[0] = 0;
    g.mana_magic_timers[1] = 0;
    g.kept_way_back.places[2].second_plane = false;
    g.kept_way_back.places[3].x = 0;

    for (int player = 0; player < COUNT(g.pad_setups_chosen); player++) {
        g.pad_setups_chosen[player] = g.pad_layouts[player];
    }
    update_all();

    for (int i = 0; i < HEROES; i++) {
        Actor *who = &g.actors[i];

        if (who->condition & AILMENT_DEAD) {
            who->act = ACT_LIES_DEAD;
            who->shields |= SHIELD_LIFE_CHANGED;
        }
    }
}

/* The number of the party's weapon of the type a hero uses, or -1. One that has never been forged is passed over: he
   keeps what he has. */
static int find_weapon(u8 type)
{
    for (int kind = WEAPON_KINDS - 1; kind >= 0; kind--) {
        u8 forged = g.pack[PACK_WEAPONS + kind].thing;

        if (forged == PACK_FREE || forged == 0) {
            continue;
        }
        int weapon = kind * WEAPON_LEVELS + forged;
        if (data.weapons[weapon].type == type) {
            return weapon;
        }
    }
    return -1;
}

/*
 * @routine C0:4CB8 StatusPartyWeapons
 * WHAT IT DOES: Gives each hero the party's weapon of the type he is using, as far as it is forged now. It is seen in his
 * hand unless an ailment hides it.
 */
void StatusPartyWeapons(void)
{
    for (int i = 0; i < HEROES; i++) {
        Actor *who = &g.actors[i];
        int weapon = find_weapon(who->weapon_type);

        if (weapon < 0) {
            continue;
        }
        who->first_weapon = (u8)weapon;
        who->changes |= CHANGED_LOOK;
        if (!(who->condition & AILMENTS_HIDE_WEAPON)) {
            who->weapon_in_hand = (u8)weapon;
        }
    }
    update_all();
}

/*
 * @routine C0:4D72 StatusHeroBuild
 * WHAT IT DOES: Builds the record of a hero who joins, at the first level, with the three pieces of armour and the weapon he
 * brings along, which also go into the party's bags as worn by him.
 */
void StatusHeroBuild(Actor *hero)
{
    int number = actor_number(hero);
    const HeroStart *start = &data.hero_starts[number];

    StatusRecordClear(hero);
    hero->kind = (u8)(NAME_HERO + number);
    hero->name = hero->kind;
    StatusHeroAbilities(hero);
    hero->hit_points = hero->hit_points_most;
    hero->magic_points = hero->magic_points_most;
    hero->changes = CHANGED_ALL;
    hero->marks = MARK_HERO;
    hero->weapon_in_hand = start->weapon;
    hero->first_weapon = start->weapon;
    for (int i = 0; i < COUNT(start->armour); i++) {
        hero->armour[i] = start->armour[i];
        if (start->armour[i] != 0) {
            SaveBagAddMarked(start->armour[i], number + 1);
        }
    }
    SaveBagAddMarked(GIVE_WEAPON + start->weapon, number + 1);
    StatusActorUpdate(hero);
}

/*
 * @routine C0:4E31 StatusRecordClear
 * WHAT IT DOES: Empties the part of an actor's record that belongs to the fighting rules, down from the spell it casts.
 */
void StatusRecordClear(Actor *who)
{
    memset(&who->spell, 0, offsetof(Actor, boss) - offsetof(Actor, spell));     /* the fields from spell to magic_forces */
    who->killer = KILLER_NONE;
    who->attacker = ACTOR_NOBODY;
    who->act = ACT_NONE;
    who->effect_turns = 0xFF;
}
