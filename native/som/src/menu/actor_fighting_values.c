/* actor_fighting_values.c: what weapon, skill and armour make of an actor: attack, hits, critical hits, elements and
   defence. */
#include "menu/actor_fighting_values.h"

#include "plus/blows.h"
#include "plus/plus.h"

enum {
    MOST_PERCENT = 99,
    TYPE_SWORD = 1,             /* Actor.weapon_type */
    TYPE_FIRST_SECOND_HALF = 5, /* from this type on only half as many blows are critical */
    MANA_SWORD = 0x80           /* Actor.weapon_elements */
};

/*
 * @routine C0:499A StatusBothManaMagics
 * WHAT IT DOES: Tells whether both Mana Magic spells are at work, which makes the Mana Sword.
 */
static bool StatusBothManaMagics(void)
{
    return g.mana_magic_timers[0] != 0 && g.mana_magic_timers[1] != 0;
}

/* How strong the Mana Sword is in the first hero's hand: a hundredth of the points of all eight skills and an eighth of the
   sum of their levels. */
static u8 mana_sword_strength(const Actor *hero)
{
    int points = 0;
    int levels = 0;

    for (int kind = 0; kind < WEAPON_KINDS; kind++) {
        points += hero->weapon_skill_points[kind];
        levels += hero->weapon_skills[kind];
    }
    return (u8)(points / 100 + levels / 8);
}

/*
 * @routine C0:48E6 StatusWeaponSkill
 * WHAT IT DOES: Notes an actor's skill level with the weapon in hand, and with the first hero whether his sword is the Mana
 * Sword and how strong it is.
 */
void StatusWeaponSkill(Actor *who)
{
    who->weapon_skill = who->weapon_skills[(who->marks & MARK_HERO) ? who->weapon_type : 0];

    if (who != &g.actors[0]) {
        return;
    }
    g.mana_sword_strength = 0;
    if (StatusBothManaMagics() && who->weapon_type == TYPE_SWORD) {
        who->weapon_elements = plus(PLUS_BONUS_WEAPON_DAMAGE) ? 0 : MANA_SWORD;      /* there it would only make the sword weaker */
        g.mana_sword_strength = mana_sword_strength(who);
    }
}

/*
 * @routine C0:49AA StatusAttackValues
 * WHAT IT DOES: Works out hit percentage and attack, and loads the weapon's ailments.
 * HOW: The hit percentage is the weapon's plus a quarter of the agility, the attack the weapon's plus the strength. The
 * ailments are loaded, and the elements of the blows cleared, only while no Mana Magic is at work and no magic lies on the
 * weapon. In a "New Game +" the magic outlasts a change of weapons, and what it does comes on top of the weapon's own.
 */
void StatusAttackValues(Actor *who, const WeaponRecord *weapon)
{
    u8 hit = (u8)(weapon->hit_percent + who->agility / 4);

    who->hit_percent = hit < MOST_PERCENT ? hit : MOST_PERCENT;
    who->attack = (u8)(weapon->attack + who->strength);
    if (plus(PLUS_PERSISTENT_SABER_BUFFS) && g.mana_magic_timers[0] == 0 && g.mana_magic_timers[1] == 0) {
        if (who->weapon_magic_left == 0)
            who->weapon_elements = 0;
        who->weapon_ailments = weapon->ailments | plus_weapon_magic_ailments(who);
    } else if (g.mana_magic_timers[0] == 0 && g.mana_magic_timers[1] == 0 && who->weapon_magic_left == 0) {
        who->weapon_elements = 0;
        who->weapon_ailments = weapon->ailments;
    }
}

/*
 * @routine C0:4A0C StatusCriticalChance
 * WHAT IT DOES: Works out how often a hero's blows are critical hits: three times the skill level plus the weapon's own
 * number, and half of that for the last three kinds of weapon.
 */
void StatusCriticalChance(Actor *who, const WeaponRecord *weapon)
{
    u8 chance = (u8)(who->weapon_skill * 3 + weapon->critical);

    who->critical = who->weapon_type >= TYPE_FIRST_SECOND_HALF ? chance / 2 : chance;
}

/* An actor is weak against the partners of the elements it resists; they stand in pairs of neighbouring bits. The moon and the
   tree are left out but in a "New Game +". */
static void set_elements(Actor *who, u8 resisted)
{
    who->resisted_elements = resisted;
    const u8 second = plus(PLUS_LUNA_AND_DRYAD_WEAKNESSES) ? 0xAA : 0x2A, first = plus(PLUS_LUNA_AND_DRYAD_WEAKNESSES) ? 0x55 : 0x15;

    who->weak_elements = (u8)((resisted << 1 & second) | (resisted >> 1 & first));
}

/*
 * @routine C0:4A2D StatusHeroElements
 * WHAT IT DOES: Works out which elements a hero resists, those of any of his three pieces of armour, and which hurt him more.
 */
void StatusHeroElements(Actor *who)
{
    u8 elements = 0;

    for (int i = 0; i < COUNT(who->armour); i++) {
        elements |= data.armour_data[who->armour[i]].elements;
    }
    set_elements(who, elements);
}

/*
 * @routine C0:4A53 StatusEnemyElements
 * WHAT IT DOES: Works out which elements an enemy resists, its own, and which hurt it more.
 */
void StatusEnemyElements(Actor *who)
{
    set_elements(who, who->elements);
}

/*
 * @routine C0:4A75 StatusHeroDefence
 * WHAT IT DOES: Works out a hero's evade percentages and defences, against blows and against magic, and the ailments that
 * cannot take hold of him.
 * HOW: A quarter of the agility or the wisdom, or all of the constitution or the wisdom, plus what the three pieces of armour
 * add. No hero can be turned into another enemy.
 */
void StatusHeroDefence(Actor *who)
{
    who->evade_percent = who->agility / 4;
    who->magic_evade_percent = who->wisdom / 4;
    who->defence = who->constitution;
    who->magic_defence = who->wisdom;
    who->guarded_ailments = AILMENT_OTHER_SHAPE;
    for (int i = 0; i < COUNT(who->armour); i++) {
        const ArmourRecord *piece = &data.armour_data[who->armour[i]];

        who->evade_percent += piece->evade;
        who->magic_evade_percent += piece->magic_evade;
        who->defence += piece->defence;
        who->magic_defence += piece->magic_defence;
        who->guarded_ailments |= piece->ailments;
    }
}
