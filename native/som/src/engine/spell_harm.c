/* spell_harm.c: the spells that hurt: damage, damage with something added, and those that take points for the caster. */
#include "engine/spell_work.h"
#include "plus/plus.h"

enum { TURNS_AROUND = 32 };             /* turns of rest of a caster who gets something back */

/*
 * @routine C8:EA8B MagicHarmPlain
 * WHAT IT DOES: The plain attacking spells: damage and nothing else.
 */
void MagicHarmPlain(SpellWork *w)
{
    MagicElement(w);
    MagicStrength(w);
    MagicDealDamage(w);
}

/*
 * @routine C8:EA97 MagicSlowDown
 * @routine C8:EBF4 MagicAilment
 * WHAT IT DOES: The spells that give an ailment and do no damage; the strength counts for the time it lasts. The earth
 * spirit's that makes the target slow is one of them.
 */
void MagicAilment(SpellWork *w)
{
    MagicElement(w);
    MagicStrength(w);
    MagicGiveAilments(w);
}

void MagicSlowDown(SpellWork *w)
{
    MagicAilment(w);
}

/*
 * @routine C8:EB39 MagicHarmDefence
 * WHAT IT DOES: Damage, and the target's defence goes down for a time.
 */
void MagicHarmDefence(SpellWork *w)
{
    Actor *target = w->target;

    MagicHarmPlain(w);
    target->magic = (target->magic & ~MAGIC_DEFENCE_UP) | MAGIC_DEFENCE_DOWN;
    target->defence_magic_time = w->effect_time;
}

/*
 * @routine C8:EB54 MagicDrainHitPoints
 * WHAT IT DOES: Takes hit points from the target and gives them to the caster; with an undead target it goes the other way,
 * against the caster's defence.
 * HOW: Not more than the loser has. The damage replaces what was waiting, the healing is added.
 */
void MagicDrainHitPoints(SpellWork *w)
{
    const u8 turns_round = plus(PLUS_HP_ABSORB_REVERSIBLE) ? 0x60 : 0x20;       /* the undead, and there ghosts too */
    Actor *loser = w->target, *gainer = w->caster;

    w->caster->rest = TURNS_AROUND;
    MagicElement(w);
    MagicStrength(w);
    if (w->target->family & turns_round) {
        loser = w->caster;
        gainer = w->target;
        MagicDefence(w, loser);
    }
    int points = w->strength > w->defence ? w->strength - w->defence : 1;
    if (points > loser->hit_points)
        points = loser->hit_points;
    loser->damage = points;
    gainer->healing += points;
}

/*
 * @routine C8:EBCA MagicHarmAttack
 * WHAT IT DOES: Damage, and the target's attack goes down for a time.
 */
void MagicHarmAttack(SpellWork *w)
{
    Actor *target = w->target;

    MagicHarmPlain(w);
    target->magic = (target->magic & ~MAGIC_ATTACK_UP) | MAGIC_ATTACK_DOWN;
    target->attack_magic_time = w->effect_time;
}

/*
 * @routine C8:EBE5 MagicHarmAilment
 * WHAT IT DOES: Damage and an ailment.
 */
void MagicHarmAilment(SpellWork *w)
{
    MagicHarmPlain(w);
    MagicGiveAilments(w);
}

/*
 * @routine C8:EC3B MagicDrainMagicPoints
 * WHAT IT DOES: Takes magic points from the target and gives them to the caster, a tenth of what the spell comes down with;
 * some kinds of beings turn it round.
 * HOW: At least 1, and not more than the loser has.
 */
void MagicDrainMagicPoints(SpellWork *w)
{
    const u8 turns_round = plus(PLUS_MP_ABSORB_REVERSIBLE) ? 0x60 : 0x40;
    Actor *loser = w->target, *gainer = w->caster;

    w->caster->rest = TURNS_AROUND;
    MagicElement(w);
    MagicStrength(w);
    if (w->target->family & turns_round) {
        loser = w->caster;
        gainer = w->target;
    }
    int points = w->strength > w->defence ? (w->strength - w->defence) / 10 : 0;
    if (points == 0)
        points = 1;
    if (points > loser->magic_points)
        points = loser->magic_points;
    loser->magic_loss += points;
    gainer->magic_gain += points;
}

/*
 * @routine C8:ED82 MagicHarmByHalf
 * WHAT IT DOES: The shade's spell that takes a part of the target's hit points, whatever its defence.
 * HOW: The middle between the hit points now and at most, divided by 10 less the level for this target. One whose death ends
 * the fight loses 1. The usual strength is worked out for nothing but g.rules_strength, and without the spell's element: the
 * factor is the one the last spell or blow has left.
 */
void MagicHarmByHalf(SpellWork *w)
{
    Actor *target = w->target;

    MagicShareLevel(w);
    MagicStrength(w);
    target->damage += target->marks & MARK_BOSS ? 1
                                                : (target->hit_points + target->hit_points_most) / 2 / (10 - g.magic_level);
}
