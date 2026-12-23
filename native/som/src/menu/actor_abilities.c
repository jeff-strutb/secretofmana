/* actor_abilities.c: an actor's five abilities (strength, agility, constitution, intelligence, wisdom) and what changes
   them. */
#include "menu/actor_abilities.h"

enum {
    LEVELS = 99,
    NAME_HERO = 0x80,           /* Actor.name of the first hero */
    MOST = 99,                  /* of an ability and of a percentage */
    MOST_DEFENCE = 999,
    BONUS_ARMOUR = 5
};

/* Whether a player leads this hero. */
static bool led_by_player(int hero)
{
    u8 bit = (u8)(1 << hero);

    for (int player = 0; player < COUNT(g.player_hero_bits); player++) {
        if ((g.player_hero_bits[player] & 0x0F) == bit) {
            return true;
        }
    }
    return false;
}

/* What the action grid adds to an ability, by the low two bits. */
static int grid_bonus(int bits)
{
    static const s8 bonuses[4] = { 0, 1, 2, -1 };

    return bonuses[bits & 3];
}

/*
 * @routine C0:464F StatusHeroAbilities
 * WHAT IT DOES: Loads what a hero has at his level: most hit points and magic points, the five abilities, and the experience
 * the next level takes. One whom no player leads then gets a little more or less strength, agility and constitution by his
 * square of the action grid.
 */
void StatusHeroAbilities(Actor *who)
{
    const HeroLevel *level = &data.hero_levels[(who->name - NAME_HERO) * LEVELS + who->level];

    who->hit_points_most = level->hit_points;
    who->magic_points_most = level->magic_points;
    who->strength = level->abilities[0];
    who->agility = level->abilities[1];
    who->constitution = level->abilities[2];
    who->intelligence = level->abilities[3];
    who->wisdom = level->abilities[4];
    who->next_level_at = u24_value(data.level_experience[who->level]);

    int hero = actor_number(who);
    if (led_by_player(hero)) {
        return;
    }
    u8 bits = data.action_grid_abilities[g.action_grid_chosen[hero]];
    who->strength += grid_bonus(bits);
    who->agility += grid_bonus(bits >> 2);
    who->constitution += grid_bonus(bits >> 4);
}

/*
 * @routine C0:474F StatusEnemyAbilities
 * WHAT IT DOES: Loads an enemy's abilities, defence and other values from its record; one that has been changed into another
 * enemy gets that one's.
 */
void StatusEnemyAbilities(Actor *who)
{
    u8 number = who->name;

    if ((who->condition & AILMENT_OTHER_SHAPE) && who->kind < 0x80) {
        number = who->kind;
    }
    const EnemyRecord *enemy = &data.enemies[number];

    who->strength = enemy->strength;
    who->agility = enemy->agility;
    who->intelligence = enemy->intelligence;
    who->wisdom = enemy->wisdom;
    who->evade_percent = enemy->evade_percent;
    who->defence = enemy->defence;
    who->magic_evade_percent = enemy->magic_evade_percent;
    who->magic_defence = enemy->magic_defence;
    who->family = enemy->family;
    who->elements = enemy->elements;
    who->magic_forces[0] = enemy->magic_forces[0];
    who->magic_forces[1] = enemy->magic_forces[1];
    who->guarded_ailments = enemy->guarded_ailments;
    who->first_weapon = enemy->weapons[0];
    who->second_weapon = enemy->weapons[1];
    who->shields &= (u8)~SHIELD_OTHER_ATTACKS;
    if (enemy->other_attacks) {
        who->shields |= SHIELD_OTHER_ATTACKS;
    }
}

/*
 * @routine C0:4AFF StatusWeaponBonuses
 * WHAT IT DOES: Adds what the weapon in hand gives to the five abilities.
 */
void StatusWeaponBonuses(Actor *who, const WeaponRecord *weapon)
{
    who->strength += weapon->bonuses[0];
    who->agility += weapon->bonuses[1];
    who->constitution += weapon->bonuses[2];
    who->intelligence += weapon->bonuses[3];
    who->wisdom += weapon->bonuses[4];
}

/*
 * @routine C0:4B90 StatusArmourBonus
 * WHAT IT DOES: Adds what one piece of armour gives to the abilities: 5 more strength, agility, constitution, intelligence or wisdom,
 * by its bits 4 to 0.
 * HOW: A mistake of the original: it is 2 less instead when the byte has a bit in common with work RAM $40, where it most
 * likely meant the number $40, bit 6 of the byte. At $40 lies how far the text's layer is scrolled down.
 */
static void StatusArmourBonus(Actor *who, u8 bits)
{
    int bonus = (bits & g.text_scroll_y) ? -2 : BONUS_ARMOUR;

    who->strength += (bits & 0x10) ? bonus : 0;
    who->agility += (bits & 0x08) ? bonus : 0;
    who->constitution += (bits & 0x04) ? bonus : 0;
    who->intelligence += (bits & 0x02) ? bonus : 0;
    who->wisdom += (bits & 0x01) ? bonus : 0;
}

/*
 * @routine C0:4B7D StatusArmourBonuses
 * WHAT IT DOES: Adds what the three pieces of armour give to the abilities.
 */
void StatusArmourBonuses(Actor *who)
{
    for (int i = 0; i < COUNT(who->armour); i++) {
        StatusArmourBonus(who, data.armour_data[who->armour[i]].fixed);
    }
}

static void limit(u8 *ability)
{
    if (*ability > MOST) {              /* also one that fell below 0 and wrapped */
        *ability = MOST;
    } else if (*ability < 1) {
        *ability = 1;
    }
}

/*
 * @routine C0:4BBE StatusLimitAbilities
 * WHAT IT DOES: Takes a sixteenth of the agility from an actor that is slowed, and holds the five abilities between 1 and 99.
 * One that fell below 0 comes out as 99.
 */
void StatusLimitAbilities(Actor *who)
{
    if (who->condition & AILMENT_SLOWED) {
        who->agility -= who->agility / 16;
    }
    limit(&who->strength);
    limit(&who->agility);
    limit(&who->constitution);
    limit(&who->intelligence);
    limit(&who->wisdom);
}

/*
 * @routine C0:4BF9 StatusLimitDefence
 * WHAT IT DOES: Holds the two defences at 999 and the two evade percentages at 99.
 */
void StatusLimitDefence(Actor *who)
{
    if (who->magic_defence > MOST_DEFENCE) {
        who->magic_defence = MOST_DEFENCE;
    }
    if (who->defence > MOST_DEFENCE) {
        who->defence = MOST_DEFENCE;
    }
    if (who->evade_percent > MOST) {
        who->evade_percent = MOST;
    }
    if (who->magic_evade_percent > MOST) {
        who->magic_evade_percent = MOST;
    }
}
