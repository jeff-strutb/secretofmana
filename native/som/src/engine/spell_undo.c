/* spell_undo.c: the spells that end what others have done: the cure, the reviver, and the one that takes magic off. */
#include "engine/spell_work.h"
#include "menu/actor_timers.h"
#include "menu/actor_values.h"
#include "menu/battle_messages.h"
#include "plus/plus.h"

/* The spell ends everything at once: at level 8, or from level 4 up with a single target. */
static bool ends_everything(const SpellWork *w)
{
    return g.magic_level == 8 || (g.magic_level >= 4 && w->caster->spell_target_count == 1);
}

/* Makes a timer shorter; it keeps 1, so that its end is still noticed. */
static void shorten(u8 *timer, u8 off)
{
    *timer = *timer > off ? *timer - off : 1;
}

static void count_off(u8 *count, u8 off)
{
    *count = *count > off ? *count - off : 0;
}

/*
 * @routine C8:E9FC MagicCureAilments
 * WHAT IT DOES: Cures the target's ailments, or makes them end sooner by a quarter of the spell's strength.
 * HOW: Tiny size goes at once in any case. A barrel and death stay.
 */
static void MagicCureAilments(SpellWork *w)
{
    Actor *target = w->target;

    target->condition &= ~AILMENT_TINY;
    if (ends_everything(w)) {
        for (int i = 0; i < AILMENT_TIMERS; i++)
            target->ailment_timers[i] = 1;
        target->condition &= AILMENT_BARREL | AILMENT_DEAD;
        return;
    }
    for (int i = 0; i < AILMENT_TIMERS; i++)
        shorten(&target->ailment_timers[i], w->effect_time);
    target->shields |= SHIELD_CURE_TRIED;
}

/*
 * @routine C8:EB9F MagicRemedy
 * WHAT IT DOES: The water spirit's cure for ailments. The directions of a confused hero may be right again.
 */
void MagicRemedy(SpellWork *w)
{
    g.magic_element_factor = 4;
    MagicStrength(w);
    MagicShareLevel(w);
    MagicCureAilments(w);
    StatusPadsTurn();
}

/*
 * @routine C8:ED04 MagicRevive
 * WHAT IT DOES: Brings a dead hero back, or one whose death ends the fight, with more hit points the higher the level for this
 * target is.
 */
void MagicRevive(SpellWork *w)
{
    Actor *target = w->target;

    if (!(target->marks & (MARK_HERO | MARK_BOSS)))
        return;
    g.magic_element_factor = 4;
    MagicStrength(w);
    MagicShareLevel(w);
    MagicCureAilments(w);
    target->condition &= ~AILMENT_DEAD;
    target->healing = w->strength / (9 - g.magic_level);
    if (target->hit_points == 0)
        target->hit_points = 1;
    target->damage = 0;
}

/*
 * @routine C8:EDCB MagicTakeOff
 * WHAT IT DOES: The shade's spell that takes magic off the target, or a part of it.
 * HOW: The level is not shared among the targets here. Off the timers comes a quarter of the strength less half the target's
 * defence against magic, off the counts of the weapon's magic and of the wall something by the level. A weapon without magic
 * has the values worked out anew, and a wall that still stands gets a message.
 */
void MagicTakeOff(SpellWork *w)
{
    Actor *target = w->target;

    target->charge = 0;
    MagicElement(w);
    MagicStrength(w);
    target->changes |= CHANGED_LOOK;
    if (ends_everything(w)) {
        target->attack_magic_time = 1;
        target->hit_magic_time = 1;
        target->evade_magic_time = 1;
        target->defence_magic_time = 1;
        target->weapon_magic_left = 0;
        target->wall_count = 0;
    } else {
        int against = target->magic_defence / 2;
        int off = w->strength / 4 > against ? w->strength / 4 - against : 0;

        shorten(&target->attack_magic_time, off);
        shorten(&target->hit_magic_time, off);
        shorten(&target->evade_magic_time, off);
        shorten(&target->defence_magic_time, off);
        count_off(&target->weapon_magic_left, (g.magic_level + 1) * 4);
        count_off(&target->wall_count, g.magic_level + 2);
    }

    if (target->wall_count == 0)
        target->shields &= plus(PLUS_COMPREHENSIVE_DISPEL) ? ~(SHIELD_SPELL_WALL | SHIELD_BARRIER) : ~SHIELD_SPELL_WALL;
    if (plus(PLUS_COMPREHENSIVE_DISPEL))
        target->sure_criticals = 0;
    if (target->weapon_magic_left == 0)
        StatusActorUpdate(target);
    if (target->shields & SHIELD_SPELL_WALL)
        TextSayNoWallUndo();
}
