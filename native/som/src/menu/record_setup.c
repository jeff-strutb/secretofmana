/* Filling an actor's record for a fight, and the party's bags for a new game. */
#include "menu/record_setup.h"

#include <string.h>

#include "data/data.h"
#include "menu/actor_values.h"
#include "menu/party_records.h"
#include "plus/plus.h"

/* Someone who does not fight: his number and no weapon, no ailments. */
static void set_up_bystander(Actor *a, u8 number)
{
    a->kind = number;
    a->name = number;
    a->condition = 0;
    a->condition_in_force = 0;
    a->condition_before = 0;
    a->weapon_in_hand = 0;
    a->second_weapon = 0;
    a->first_weapon = 0;
    a->marks = 0;
    a->changes = CHANGED_ALL;
    StatusActorUpdate(a);
}

static u32 twice(u32 value, u32 most) { return value * 2 < most ? value * 2 : most; }

/*
 * @routine C0:55EC EnemySetUpRecord
 * WHAT IT DOES: Fills an actor's record: with an enemy's numbers, or, for a number of $80 and more, with nothing but the
 * number, for one who does not fight. In a "New Game +" an enemy has twice as much of what it can lose, and is worth twice as much.
 */
void EnemySetUpRecord(Actor *a, u8 number)
{
    if (number >= 0x80) {
        set_up_bystander(a, number);
        return;
    }

    const EnemyRecord *enemy = &data.enemies[number];
    StatusRecordClear(a);
    a->hit_points = a->hit_points_most = enemy->hit_points;
    a->family = enemy->family;
    a->elements = enemy->elements;
    a->defence = enemy->defence;
    a->magic_defence = enemy->magic_defence;
    a->guarded_ailments = enemy->guarded_ailments;
    a->first_weapon = enemy->weapons[0];
    a->second_weapon = enemy->weapons[1];
    a->strength = enemy->strength;
    a->agility = enemy->agility;
    a->intelligence = enemy->intelligence;
    a->wisdom = enemy->wisdom;
    a->experience = enemy->experience;
    a->money = enemy->money;
    a->kind = number;
    a->name = number;
    a->level = enemy->level;
    a->magic_points = a->magic_points_most = enemy->magic_points;
    if (plus(PLUS_MONSTER_STAT_MODIFIERS)) {
        a->hit_points = a->hit_points_most = (u16)twice(enemy->hit_points, 0xFFFF);
        a->magic_points = a->magic_points_most = (u8)twice(enemy->magic_points, 0xFF);
        a->experience = twice(enemy->experience, 0xFFFF);
        a->money = (u16)twice(enemy->money, 0xFFFF);
    }
    a->evade_percent = enemy->evade_percent;
    a->magic_evade_percent = enemy->magic_evade_percent;
    a->chest_kind = enemy->chest_kind;
    a->shields = enemy->shields;
    a->magic_skills[0] = enemy->magic_skill;
    a->weapon_skills[0] = enemy->weapon_skill;
    a->weapon_in_hand = a->first_weapon;
    StatusEnemyUpdate(a);
    a->chest_chance = data.drops[a->name].chest_chance;
    if (a->marks & MARK_SPECIAL)
        a->body_set = SET_PERSON_FRAMES;
}

/*
 * @routine C0:5745 SaveNewGameBags
 * WHAT IT DOES: Empties the party's bags and sets the money and a few other numbers as a new game has them.
 */
void SaveNewGameBags(void)
{
    memset(g.names, 0xFF, sizeof g.names);
    for (int place = 0; place < PACK_PLACES; place++)
        g.pack[place] = (PackPlace){ .thing = PACK_FREE };
    g.pack[PACK_HELMETS + PACK_ROW_USED].thing = PACK_CLOSED;
    g.pack[PACK_ARMOUR + PACK_ROW_USED].thing = PACK_CLOSED;
    g.pack[PACK_ACCESSORIES + PACK_ROW_USED].thing = PACK_CLOSED;

    /* the third byte of the money is cleared by SaveClearGame, which comes before */
    g.party_money = (g.party_money & 0xFF0000) | data.new_game_money[0];
    g.event_flags[FLAG_HERO_EXTRA_FORCE] = data.new_game_extra_force[0];
    g.event_flags[FLAG_HERO_EXTRA_FORCE + 1] = data.new_game_extra_force[1];
    for (int hero = 0; hero < HEROES; hero++) {
        g.member_fighting_ways[hero] = data.new_game_fighting_ways[hero];
        g.action_grid_chosen[hero] = data.new_game_grid_squares[hero];
    }
}
