/* flyer_attack.c: the flying boss in its fighting place: the spells it casts from there. */
#include "actor/flyer_parts.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/color_sets.h"
#include "actor/enemy_script.h"
#include "engine/spell_levels.h"
#include "engine/spells.h"
#include "plus/plus.h"

/* The spells, numbers of the game's list of spells: a wall against spells for itself, one against a character who has
   such a wall, and one for others. */
enum { SPELL_OWN_WALL = 0x22, SPELL_PLAIN = 0x28 };

/*
 * @routine C2:9445 FlyerSpellCast
 * @routine C2:9424 FlyerSpellFirst
 * @routine C2:943D FlyerSpellSixth
 * @routine C2:9442 FlyerSpellSeventh
 * @routine C2:9411 FlyerCastNumber
 * WHAT IT DOES: Casts a spell on the boss itself or on the character it looks at.
 * HOW: The original numbers its spells and has a small routine for each; those that are never asked for are left out.
 * A spell with a show of its own would hold the others until it is over (ActorCastSpellNow), but none of these has one: that
 * takes level 8. The boss's skill is 8, but a boss reaches that level only with skill points, which no enemy has; so it
 * casts with 7.
 */
static void cast_spell(Actor *a, int spell, SpellWhom whom)
{
    EnemyPrepareSpell(a, spell, whom);
    if (!MagicSpellCast(a))
        return;
    a->effect = EFFECT_NONE;
    a->missiles_fly = false;
    ActorCastSpellNow(a);
}

/*
 * @routine C2:93EE FlyerCastOnHero
 * WHAT IT DOES: Casts by the state of the character the boss looks at: on one with a wall against spells always, on another
 * one time in three.
 */
static void cast_on_hero(Actor *a)
{
    if (g.actors[a->boss.nearest_hero].shields & SHIELD_SPELL_WALL)
        cast_spell(a, SPELL_TAKES_MAGIC_OFF, FOR_ONE_HERO);
    else if (ActorRandom(2) == 0)
        cast_spell(a, SPELL_PLAIN, FOR_ONE_HERO);
}

/*
 * @routine C2:93CB FlyerCastSpell
 * WHAT IT DOES: Casts the boss's wall against spells, or, while it has one, a spell on the nearest character.
 */
static void cast_next(Actor *a)
{
    ActorLookAtNearestEight(a);
    if ((a->shields & SHIELD_SPELL_WALL) || plus(PLUS_HARDER_FINAL_BOSS))
        cast_on_hero(a);
    else
        cast_spell(a, SPELL_OWN_WALL, FOR_ITSELF);
}

/*
 * @routine C2:9381 FlyerFight
 * WHAT IT DOES: The boss stands before the characters and casts a spell each time its wait is over. After four seconds it
 * leaves. Once it is beaten the last two sets of the sprites' colours but one fade, and its end begins.
 */
void FlyerFight(Actor *a)
{
    if (a->condition & AILMENT_DEAD) {
        a->boss.state = FLYER_DEATH_WAITS;
        a->boss.frames = 0;
        EffectFadeStart(0x78, 0x84, 13);
        EffectFadeStart(0x78, 0x85, 14);
        return;
    }
    if (a->boss.rested >= a->boss.pause) {
        ActorSetAttackWait(a);
        a->boss.rested = 0;
        cast_next(a);
    }
    if (a->boss.frames >= 240)
        a->boss.state = FLYER_LEAVES;
}
