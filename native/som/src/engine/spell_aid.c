/* spell_aid.c: the spells that help: magic on weapons, better values, healing, walls, and the one that analyzes. */
#include "data/data.h"
#include "engine/spell_work.h"
#include "menu/actor_values.h"
#include "menu/battle_messages.h"
#include "plus/plus.h"

/* Works out the strength of a spell to which no element counts: it is doubled. */
static void strength_without_element(SpellWork *w)
{
    g.magic_element_factor = 4;
    MagicStrength(w);
}

/*
 * @routine C8:EABF MagicSaber
 * WHAT IT DOES: Puts magic on the target's weapon: an element, an ailment and more strength for a number of blows.
 * HOW: Older magic is taken off the weapon first, by working out the values anew without it.
 */
static void MagicSaber(SpellWork *w, u8 element)
{
    Actor *target = w->target;

    target->weapon_magic_left = 0;
    StatusActorUpdate(target);
    strength_without_element(w);
    target->weapon_elements |= element;
    target->weapon_ailments |= w->spell->ailments;
    MagicShareLevel(w);
    target->weapon_magic_left = (g.magic_level + 1) * 4;
    target->weapon_magic = g.magic_level;
}

/*
 * @routine C8:EAA3 MagicSaberEarth
 * @routine C8:EAA8 MagicSaberWater
 * @routine C8:EAAD MagicSaberFire
 * @routine C8:EAB2 MagicSaberWind
 * @routine C8:EAB7 MagicSaberLight
 * @routine C8:EABC MagicSaberMoon
 * WHAT IT DOES: The six spirits that have a spell for a weapon, each with its element; the blows with the moon's drain hit
 * points instead.
 */
void MagicSaberEarth(SpellWork *w) { MagicSaber(w, 0x01); }
void MagicSaberWater(SpellWork *w) { MagicSaber(w, 0x04); }
void MagicSaberFire(SpellWork *w) { MagicSaber(w, 0x08); }
void MagicSaberWind(SpellWork *w) { MagicSaber(w, 0x02); }
void MagicSaberLight(SpellWork *w) { MagicSaber(w, 0x20); }
void MagicSaberMoon(SpellWork *w) { MagicSaber(w, 0x40); }
void MagicSaberShade(SpellWork *w) { MagicSaber(w, 0x10); }

/*
 * @routine C8:EB04 MagicSpeedUp
 * WHAT IT DOES: Raises the target's hit and evade for a time.
 */
void MagicSpeedUp(SpellWork *w)
{
    Actor *target = w->target;

    strength_without_element(w);
    target->magic = (target->magic & ~(MAGIC_HIT_DOWN | MAGIC_EVADE_DOWN)) | MAGIC_HIT_UP | MAGIC_EVADE_UP;
    target->evade_magic_time = w->effect_time;
    target->hit_magic_time = w->effect_time;
}

/*
 * @routine C8:EB20 MagicDefenceUp
 * WHAT IT DOES: Raises the target's defence for a time.
 */
void MagicDefenceUp(SpellWork *w)
{
    Actor *target = w->target;

    strength_without_element(w);
    target->magic = (target->magic & ~MAGIC_DEFENCE_DOWN) | MAGIC_DEFENCE_UP;
    target->defence_magic_time = w->effect_time;
}

/*
 * @routine C8:EBB3 MagicHeal
 * WHAT IT DOES: Gives the target hit points, as many as the spell is strong.
 */
void MagicHeal(SpellWork *w)
{
    strength_without_element(w);
    w->target->healing += w->strength;
}

/*
 * @routine C8:EC00 MagicAnalyze
 * WHAT IT DOES: Looks into the target: tells an actor's values, or notices the trap in a chest, if the spell's level reaches
 * the trap's.
 */
void MagicAnalyze(SpellWork *w)
{
    enum { KIND_OPENED_CHEST = 0xEA };
    Actor *target = w->target;

    if (target->kind != KIND_OPENED_CHEST)
        TextSayAnalyzed(target);
    else if (data.drops[target->drop_number].trap_level <= g.magic_level)
        target->hit_points_most = 0xFF;                 /* not 0: whoever opens it knows of the trap (chest_open.c) */
}

/*
 * @routine C8:ECB5 MagicMoonBoost
 * WHAT IT DOES: Raises the target's attack and lowers its evade for a time.
 */
void MagicMoonBoost(SpellWork *w)
{
    Actor *target = w->target;

    strength_without_element(w);
    if (plus(PLUS_SPELL_BALANCE_OVERHAUL)) {
        target->magic = (target->magic & (u8)~MAGIC_ATTACK_DOWN) | MAGIC_ATTACK_UP;
        target->attack_magic_time = w->effect_time;
        return;
    }
    target->magic = (target->magic & ~(MAGIC_ATTACK_DOWN | MAGIC_EVADE_UP)) | MAGIC_ATTACK_UP | MAGIC_EVADE_DOWN;
    target->attack_magic_time = w->effect_time;
    target->evade_magic_time = w->effect_time;
}

/*
 * @routine C8:ECD1 MagicMoonEnergy
 * WHAT IT DOES: Gives the target a number of blows that are sure to be critical, one more than the level for this target.
 */
void MagicMoonEnergy(SpellWork *w)
{
    MagicShareLevel(w);
    w->target->sure_criticals = g.magic_level + 1;
}

/* Starts one of the two timers of the Mana Magic, if the boy has a sword in hand; other magic on it ends. */
static void mana_magic(SpellWork *w, u8 *timer)
{
    enum { SWORD = 1 };
    Actor *boy = &g.actors[BOY];

    if (boy->weapon_type != SWORD)
        return;
    boy->weapon_magic_left = 0;
    strength_without_element(w);
    *timer = w->effect_time;
}

/*
 * @routine C8:ECEA MagicManaFirst
 * @routine C8:ED68 MagicManaSecond
 * WHAT IT DOES: The two halves of the Mana Magic, the one that goes by intelligence and the one that goes by wisdom.
 */
void MagicManaFirst(SpellWork *w) { mana_magic(w, &g.mana_magic_timers[0]); }
void MagicManaSecond(SpellWork *w) { mana_magic(w, &g.mana_magic_timers[1]); }

/*
 * @routine C8:ED53 MagicWall
 * WHAT IT DOES: Puts a wall around the target that throws spells back, two more than the level for this target.
 */
void MagicWall(SpellWork *w)
{
    MagicShareLevel(w);
    w->target->shields |= SHIELD_SPELL_WALL;
    w->target->wall_count = g.magic_level + 2;
}

/*
 * @routine C8:EEB7 MagicBarrier
 * WHAT IT DOES: Puts a barrier around the target that takes damage in its place: as much as the spell is strong, but not more
 * than the target's most hit points, and off each blow half the target's defence, shared among the targets.
 */
void MagicBarrier(SpellWork *w)
{
    Actor *target = w->target;

    strength_without_element(w);
    target->shields |= SHIELD_BARRIER;
    target->fire_barrier = 0;
    int off = target->defence / 2 / w->caster->spell_target_count;
    target->wall_strength = (u8)(off < 0xFF ? off : 0xFF);
    target->wall_points = w->strength < target->hit_points_most ? w->strength : target->hit_points_most;
}
