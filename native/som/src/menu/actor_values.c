/* actor_values.c: an actor's values worked out anew: which kind of actor it is, and the order of the steps for each. */
#include "menu/actor_values.h"

#include "data/data.h"
#include "menu/actor_abilities.h"
#include "menu/actor_fighting_values.h"

enum {
    /* numbers of Actor.name */
    NAME_SPECIAL_1 = 0x20, NAME_SPECIAL_2 = 0x2E, NAME_SPECIAL_3 = 0x3F,
    NAME_FIRST_WAITING = 0x55,
    NAME_FIRST_BOSS = 0x57,
    NAME_HERO = 0x80,
    NAME_AFTER_HEROES = 0x83,

    ENEMIES_GUARDED = AILMENT_TINY | AILMENT_MOOGLE     /* these never take hold of an enemy */
};

/*
 * @routine C0:47DD StatusActorTellKind
 * WHAT IT DOES: Finds out by its name what an actor is, and notes it in its marks with the sound of its blows and its extra
 * force. The three special enemies keep the extra force they have; the two that wait for a spell are frozen.
 */
static void StatusActorTellKind(Actor *who)
{
    who->blow_sound = data.object_kinds[who->kind].blow_sound;
    who->marks &= MARK_ACTED_ON | MARK_AT_CHEST | MARK_TELL_SCRIPT;

    if (who->name >= NAME_AFTER_HEROES) {
        who->marks |= MARK_NO_FIGHTER;
    } else if (who->name >= NAME_HERO) {
        who->marks |= MARK_HERO;
        who->extra_force = g.event_flags[FLAG_HERO_EXTRA_FORCE];
    } else if (who->name == NAME_SPECIAL_1 || who->name == NAME_SPECIAL_2 || who->name == NAME_SPECIAL_3) {
        who->marks |= MARK_SPECIAL;
    } else {
        who->extra_force = g.event_flags[FLAG_ENEMY_EXTRA_FORCE];
        if (who->name >= NAME_FIRST_BOSS) {
            who->marks |= MARK_BOSS;
        } else if (who->name >= NAME_FIRST_WAITING) {
            who->marks |= MARK_WAITS_FOR_SPELL;
            who->condition = (u16)((who->condition & 0xFF00) | AILMENT_FROZEN);
        }
    }
}

/* The steps for a hero: level, weapon, armour, limits. */
static void work_out_hero(Actor *who)
{
    const WeaponRecord *weapon = &data.weapons[who->first_weapon];

    StatusHeroAbilities(who);
    who->weapon_type = weapon->type;
    StatusWeaponSkill(who);
    StatusArmourBonuses(who);
    StatusWeaponBonuses(who, weapon);
    StatusLimitAbilities(who);
    StatusAttackValues(who, weapon);
    StatusCriticalChance(who, weapon);
    StatusHeroElements(who);
    StatusHeroDefence(who);
    StatusLimitDefence(who);
    who->ailment_chance = weapon->ailment_chance;
}

/*
 * @routine C0:45E6 StatusBossWorkOut
 * WHAT IT DOES: Works out the values of a great enemy, whose weapons stand in a table of their own.
 * HOW: The number in weapon_in_hand counts. Its skill level is also the charge of every blow.
 */
static void StatusBossWorkOut(Actor *who)
{
    StatusActorTellKind(who);
    StatusEnemyAbilities(who);
    StatusLimitAbilities(who);
    StatusEnemyElements(who);
    who->guarded_ailments |= ENEMIES_GUARDED;

    const BossWeapon *weapon = &data.boss_weapons[who->weapon_in_hand];
    who->weapon_ailments = weapon->ailments;
    who->weapon_elements = 0;               /* the original's table has elements, but none in any entry */
    who->hit_percent = weapon->hit_percent;
    who->attack = (u8)(weapon->attack + who->strength);
    who->ailment_chance = weapon->ailment_chance;
    who->weapon_skill = who->weapon_skills[0];
    who->charge = who->weapon_skills[0];
    StatusLimitDefence(who);
}

/*
 * @routine C0:4597 StatusEnemyWorkOut
 * WHAT IT DOES: Works out the values of an enemy that uses one of the common weapons; a great enemy goes its own way.
 */
static void StatusEnemyWorkOut(Actor *who)
{
    if (who->marks & MARK_BOSS) {
        StatusBossWorkOut(who);
        return;
    }
    StatusWeaponSkill(who);
    StatusEnemyAbilities(who);

    const WeaponRecord *weapon = &data.weapons[who->second_in_hand ? who->second_weapon : who->first_weapon];
    StatusWeaponBonuses(who, weapon);
    StatusLimitAbilities(who);
    StatusAttackValues(who, weapon);
    who->critical = weapon->critical;
    who->ailment_chance = weapon->ailment_chance;
    StatusEnemyElements(who);
    who->guarded_ailments |= ENEMIES_GUARDED;
    StatusLimitDefence(who);
}

/*
 * @routine C0:4530 StatusActorUpdate
 * WHAT IT DOES: Works out all fighting values of an actor from its level, weapon and armour. One that does not fight has none.
 */
void StatusActorUpdate(Actor *who)
{
    StatusActorTellKind(who);
    if (who->marks & MARK_NO_FIGHTER) {
        return;
    }
    if (who->marks & MARK_HERO) {
        work_out_hero(who);
    } else {
        StatusEnemyWorkOut(who);
    }
}

/*
 * @routine C0:457C StatusEnemyUpdate
 * WHAT IT DOES: Works out the values of an enemy that has just been set up, and has its look made anew. One that does not
 * fight, or waits for a spell, is left as it is.
 */
void StatusEnemyUpdate(Actor *who)
{
    StatusActorTellKind(who);
    if (who->marks & (MARK_NO_FIGHTER | MARK_WAITS_FOR_SPELL)) {
        return;
    }
    who->changes |= CHANGED_LOOK;
    StatusEnemyWorkOut(who);
}

/*
 * @routine C0:45D6 StatusActorSetWeapon
 * WHAT IT DOES: Gives a great enemy another weapon and works out its values with it.
 */
void StatusActorSetWeapon(Actor *who, u8 weapon)
{
    who->weapon_in_hand = weapon;
    StatusBossWorkOut(who);
}
