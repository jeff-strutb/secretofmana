/* The spells that hurt: damage, damage with something added, and those that take points for the caster. */
#include "som.h"

enum {
    ATTACK = 0xC0, ATTACK_DOWN = 0x80,      /* magic on an actor, $E1B0 */
    DEFENCE = 0x03, DEFENCE_DOWN = 0x02,
    TURNS_AROUND = 32                       /* rest of a caster who gets something back */
};

/* Points less a defence, 1 at the least. */
static u16 at_least_one(u16 points)
{
    return (points & 0x8000) || points == 0 ? 1 : points;
}

/*
 * @routine C8:EA8B MagicHarmPlain
 * WHAT IT DOES: The plain attacking spells: damage and nothing else. Eleven spells are of this
 * kind.
 * HOW: The element's factor, the strength, the damage.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicHarmPlain(void)
{
    u16 target = rd16(rules_second);

    MagicElement(target);
    (void)MagicStrength(target);
    return MagicDealDamage(target);
}

/*
 * @routine C8:EA97 MagicSlowDown
 * WHAT IT DOES: The earth spirit's spell that makes the target slow.
 * HOW: The strength is worked out, for the time it lasts, and the ailments in the spell's record are given.
 * No damage.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicSlowDown(void)
{
    u16 target = rd16(rules_second);

    MagicElement(target);
    (void)MagicStrength(target);
    return MagicGiveAilments(target);
}

/*
 * @routine C8:EB39 MagicHarmDefence
 * WHAT IT DOES: Damage, and the target's defence goes down for a time.
 * HOW: The two lowest bits of $E1B0 become 2; the time is a quarter of the spell's strength.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicHarmDefence(void)
{
    u16 target = rd16(rules_second);
    u16 done;

    MagicElement(target);
    (void)MagicStrength(target);
    done = MagicDealDamage(target);
    wr8(actor_magic + target, (rd8(actor_magic + target) & (0xFF ^ DEFENCE)) | DEFENCE_DOWN);
    wr8(actor_defence_magic_time + target, rd8(rules_effect_time));
    return done;
}

/*
 * @routine C8:EB54 MagicDrainHitPoints
 * WHAT IT DOES: Takes hit points from the target and gives them to the caster; with an undead target it goes
 * the other way.
 * HOW: Strength less defence, 1 at the least, and not more than the loser has. For an undead target the
 * defence is worked out again, now the caster's. The damage replaces what was waiting, the healing is added.
 * WAITS: no.
 * Entry: the caster's record, the target's offset at $0385. Exit: the healing that now waits; only the high
 * byte is wanted.
 */
u16 MagicDrainHitPoints(u16 caster)
{
    enum { UNDEAD = 0x20 };
    u16 loser = rd16(rules_second);
    u16 gainer, points;

    wr8(actor_rest + caster, TURNS_AROUND);
    MagicElement(loser);
    gainer = MagicStrength(loser).y;
    if (rd8(actor_family + loser) & UNDEAD) {
        MagicDefence(rd16(rules_first));
        loser = rd16(rules_first);
        gainer = rd16(rules_second);
    }
    points = rd16(magic_strength);
    points = at_least_one((u16)(points - rd16(magic_defence)));
    if (points >= rd16(object_hit_points + loser)) {
        points = rd16(object_hit_points + loser);
    }
    wr16(rules_scratch, points);
    wr16(actor_damage + loser, points);
    points = rd16(rules_scratch);
    points = (u16)(points + rd16(actor_healing + gainer));
    wr16(actor_healing + gainer, points);
    return points;
}

/*
 * @routine C8:EBCA MagicHarmAttack
 * WHAT IT DOES: Damage, and the target's attack goes down for a time.
 * HOW: The two highest bits of $E1B0 become 2; the time is a quarter of the spell's strength.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicHarmAttack(void)
{
    u16 target = rd16(rules_second);
    u16 done;

    MagicElement(target);
    (void)MagicStrength(target);
    done = MagicDealDamage(target);
    wr8(actor_magic + target, (rd8(actor_magic + target) & (0xFF ^ ATTACK)) | ATTACK_DOWN);
    wr8(actor_attack_magic_time + target, rd8(rules_effect_time));
    return done;
}

/*
 * @routine C8:EBE5 MagicHarmAilment
 * WHAT IT DOES: Damage and an ailment.
 * HOW: Which ailment is in the spell's record.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicHarmAilment(void)
{
    u16 target = rd16(rules_second);

    MagicElement(target);
    (void)MagicStrength(target);
    (void)MagicDealDamage(target);
    return MagicGiveAilments(target);
}

/*
 * @routine C8:EBF4 MagicAilment
 * WHAT IT DOES: The spells that give an ailment and do no damage: four of them.
 * HOW: The same steps as MagicSlowDown; which ailment is in the spell's record.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicAilment(void)
{
    u16 target = rd16(rules_second);

    MagicElement(target);
    (void)MagicStrength(target);
    return MagicGiveAilments(target);
}

/*
 * @routine C8:EC3B MagicDrainMagicPoints
 * WHAT IT DOES: Takes magic points from the target and gives them to the caster; with a target that has bit 6
 * of $E192 it goes the other way.
 * HOW: A tenth of strength less defence, 1 at the least, and not more than the loser has.
 * WAITS: no.
 * Entry: the caster's record, the target's offset at $0385. Exit: strength less defence; only the high byte
 * is wanted.
 */
u16 MagicDrainMagicPoints(u16 caster)
{
    enum { TURNS_MAGIC_ROUND = 0x40 };
    u16 loser = rd16(rules_second);
    u16 gainer, force;
    u8 points;

    wr8(actor_rest + caster, TURNS_AROUND);
    MagicElement(loser);
    gainer = MagicStrength(loser).y;
    force = rd16(rules_strength);
    force = (u16)(force - rd16(magic_defence));
    if (force & 0x8000) {
        force = 0;
    }
    wr16(WRDIVL, force);
    wr8(WRDIVB, 10);
    if (rd8(actor_family + loser) & TURNS_MAGIC_ROUND) {
        u16 target = loser;
        loser = gainer;
        gainer = target;
    }
    points = rd8(RDDIVL);
    if (points == 0) {
        points = 1;
    }
    if (points >= rd8(object_magic_points + loser)) {
        points = rd8(object_magic_points + loser);
    }
    wr8(rules_scratch, points);
    points = rd8(actor_magic_loss + loser);
    points = (u8)(points + rd8(rules_scratch));
    wr8(actor_magic_loss + loser, points);
    points = rd8(actor_magic_gain + gainer);
    points = (u8)(points + rd8(rules_scratch));
    wr8(actor_magic_gain + gainer, points);
    return force;
}

/*
 * @routine C8:ED82 MagicHarmByHalf
 * WHAT IT DOES: The shade's spell that takes a part of the target's hit points, whatever its defence.
 * HOW: The middle between the hit points now and at most, divided by 10 less the level for this target. One
 * whose death ends the fight loses 1. The usual strength is worked out and thrown away; this spell does not
 * set the element's factor for it, so that it goes by the one the last spell or blow left at $038F.
 * WAITS: no.
 * Entry: the caster's record, the target's offset at $0385. Exit: the damage that now waits; only the high
 * byte is wanted.
 */
u16 MagicHarmByHalf(u16 caster)
{
    enum { ENDS_FIGHT = 0x0040 };
    u16 target = rd16(rules_second);
    u16 points, marks;

    MagicShareLevel(caster);
    (void)MagicStrength(target);
    points = rd16(object_hit_points + target);
    points = (u16)(points + rd16(object_hit_points_most + target));
    wr16(WRDIVL, points >> 1);
    wr8(WRDIVB, (u8)(10 - rd8(magic_level)));
    wr16(magic_strength, rd16(RDDIVL));
    marks = rd16(actor_marks + target);
    points = rd16(magic_strength);
    if (marks & ENDS_FIGHT) {
        points = 1;
    }
    points = (u16)(points + rd16(actor_damage + target));
    wr16(actor_damage + target, points);
    return points;
}
