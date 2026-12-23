/* spell_levels.c: the rules for spells: casting, the level, the skill that grows by it, the wall that throws a spell back. */
#include "engine/spell_levels.h"
#include "data/data.h"
#include "menu/mana_magic.h"
#include "engine/spell_work.h"
#include "engine/spells.h"
#include "menu/battle_messages.h"
#include "menu/mana_magic.h"
#include "menu/status_money.h"
#include "menu/ring_targets.h"
#include "menu/status_random.h"
#include "plus/plus.h"
#include <stdlib.h>

/* Where the level of an actor's magic and the points towards the next one stand: a hero has them for each spirit, an enemy
   only one of each. */
static int skill_place(const Actor *who)
{
    return who->marks & MARK_HERO ? who->spell_spirit : 0;
}

/* The target is among those the caster aimed at. */
static bool was_aimed_at(const Actor *caster, const Actor *target)
{
    for (int i = 0; i < COUNT(caster->spell_targets); i++) {
        if (caster->spell_targets[i] == target - g.actors + 1)
            return true;
    }
    return false;
}

/* `who` can take a spell that is thrown back by `from`: he is less than 240 dots away, both ways added. */
static bool can_take_spell(const Actor *who, const Actor *from)
{
    return who->state == 1 && !(who->condition & AILMENT_DEAD) && !(who->marks & (MARK_WAITS_FOR_SPELL | MARK_NO_FIGHTER))
        && g.map_has_fights && abs(who->x - from->x) + abs(who->y - from->y) < 240;
}

/* The first of the other side who can take the spell, in one of four orders by chance. */
static Actor *thrown_to(const Actor *target)
{
    Actor *side = target->marks & MARK_HERO ? &g.actors[HEROES] : &g.actors[0];
    const u8 *order = data.wall_target_orders[StatusRandom() & 3];

    for (int i = 0; i < 3; i++) {
        if (can_take_spell(&side[order[i]], target))
            return &side[order[i]];
    }
    return NULL;
}

/*
 * @routine D0:4C82 MagicSpellReach
 * WHAT IT DOES: A spell reaches its target: it does its work, or the wall around the target throws it back at somebody else.
 * HOW: The wall does not help against the Mana Magic and the spell that takes magic off, nor when the target is not one of
 * those aimed at, so that a spell comes back only once. Each time wears the wall down. If there is nobody to throw it at the
 * spell does its work after all.
 */
Actor *MagicSpellReach(Actor *caster, Actor *target)
{
    if ((target->marks & MARK_HERO) && (target->condition & AILMENT_DEAD))
        target->shields |= SHIELD_LIFE_CHANGED;

    bool goes_through = caster->spell == SPELL_MANA_BY_INTELLIGENCE || caster->spell == SPELL_MANA_BY_WISDOM
        || caster->spell == SPELL_TAKES_MAGIC_OFF || (plus_game() && (data.spells[caster->spell].targets & TARGET_THROUGH_WALL));
    if ((target->shields & SHIELD_SPELL_WALL) && !goes_through && was_aimed_at(caster, target)) {
        if (--target->wall_count == 0)
            target->shields &= ~SHIELD_SPELL_WALL;
        Actor *other = thrown_to(target);
        if (other != NULL) {
            TextSayMagicRepelled();
            return other;
        }
    }
    MagicSpellWorks(caster, target);
    return NULL;
}

/*
 * @routine D0:4EAC MagicSetSpellLevel
 * WHAT IT DOES: Settles the level a spell is cast with: the caster's own. For a hero and for one whose death ends the fight
 * level 8 only comes by chance, the more often the more points he has.
 */
static void MagicSetSpellLevel(Actor *caster, int points)
{
    caster->spell_level = g.magic_level;
    if ((caster->marks & (MARK_HERO | MARK_BOSS)) && g.magic_level == SPELL_LEVEL_MOST && StatusRandom() / 2 + 1 >= points)
        caster->spell_level--;
}

/*
 * @routine D0:4D9E MagicSpellCast
 * @routine D0:4E6E MagicTakeLevel
 * WHAT IT DOES: An actor casts its spell: the level is settled and the magic points are looked at.
 * HOW: The message with the spell's name tells the caster's own level, even when the spell comes out one lower.
 */
bool MagicSpellCast(Actor *caster)
{
    int place = skill_place(caster);

    for (int i = 0; i < COUNT(caster->spell_reached); i++)
        caster->spell_reached[i] = ACTOR_NOBODY;
    g.magic_level = caster->magic_skills[place];
    MagicSetSpellLevel(caster, caster->magic_skill_points[place]);
    return StatusSpellCost(caster, caster->spell);
}

/*
 * @routine D0:4DCD MagicSkillGain
 * WHAT IT DOES: Gives a hero skill points for a spell, and at 100 the next level with that spirit, with a message and a sound.
 * HOW: Only below the limit the story has set, where 8 stands for 9. The higher the level the less a spell is worth, and half
 * of that on a map without fights. At level 8 the points stop at 99.
 */
void MagicSkillGain(Actor *caster)
{
    enum { FULL = 100, SOUND_LEVEL_UP = 0xCF };

    if (!(caster->marks & MARK_HERO))
        return;
    u8 *level = &caster->magic_skills[caster->spell_spirit];
    u8 *points = &caster->magic_skill_points[caster->spell_spirit];
    int limit = g.event_flags[FLAG_HERO_EXTRA_FORCE];

    if (limit == SPELL_LEVEL_MOST)
        limit++;
    if (*level >= limit)
        return;
    int worth = (plus(PLUS_FASTER_SPELL_GRINDING) ? 12 : 9) - *level;
    *points += g.map_has_fights ? worth : worth / 2;
    if (*points < FULL)
        return;
    if (*level == SPELL_LEVEL_MOST) {
        *points = FULL - 1;
        return;
    }
    *points = 0;
    ++*level;
    TextSayMagicSkillUp(caster, *level);
    StatusPlaySound(SOUND_LEVEL_UP);
}
