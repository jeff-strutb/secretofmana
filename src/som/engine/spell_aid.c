/* The spells that help: magic on weapons, better values, healing, walls, and the one that analyzes. */
#include "som.h"

enum {
    ATTACK = 0xC0, ATTACK_UP = 0x40,        /* magic on an actor, $E1B0 */
    HIT = 0x30, HIT_UP = 0x10,
    EVADE = 0x0C, EVADE_UP = 0x04, EVADE_DOWN = 0x08,
    DEFENCE = 0x03, DEFENCE_UP = 0x01,
    DOUBLE = 4                              /* the element's factor for all spells that help */
};

/* Works out the strength of a spell to which no element counts. */
static struct r_a16_y16 strength_without_element(u16 target)
{
    wr8(magic_element_factor, DOUBLE);
    return MagicStrength(target);
}

/*
 * @routine C8:EAA3 MagicSaberEarth
 * WHAT IT DOES: Puts the earth spirit's magic on the target's weapon.
 * HOW: MagicSaber with element bit 0.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicSaberEarth(void)
{
    return MagicSaber(0x01);
}

/*
 * @routine C8:EAA8 MagicSaberWater
 * WHAT IT DOES: Puts the water spirit's magic on the target's weapon.
 * HOW: MagicSaber with element bit 2.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicSaberWater(void)
{
    return MagicSaber(0x04);
}

/*
 * @routine C8:EAAD MagicSaberFire
 * WHAT IT DOES: Puts the fire spirit's magic on the target's weapon.
 * HOW: MagicSaber with element bit 3.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicSaberFire(void)
{
    return MagicSaber(0x08);
}

/*
 * @routine C8:EAB2 MagicSaberWind
 * WHAT IT DOES: Puts the wind spirit's magic on the target's weapon.
 * HOW: MagicSaber with element bit 1.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicSaberWind(void)
{
    return MagicSaber(0x02);
}

/*
 * @routine C8:EAB7 MagicSaberLight
 * WHAT IT DOES: Puts the light spirit's magic on the target's weapon.
 * HOW: MagicSaber with element bit 5.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicSaberLight(void)
{
    return MagicSaber(0x20);
}

/*
 * @routine C8:EABC MagicSaberMoon
 * WHAT IT DOES: Puts the moon spirit's magic on the target's weapon, whose blows then drain hit points.
 * HOW: MagicSaber with bit 6, which the rules of a blow take for draining.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicSaberMoon(void)
{
    return MagicSaber(0x40);
}

/*
 * @routine C8:EABF MagicSaber
 * WHAT IT DOES: Puts magic on a weapon: an element, an ailment and more strength for a number of blows.
 * HOW: The count of blows is cleared and the actor's values are worked out anew, which takes older magic off
 * the weapon. Then the element and the ailments of the spell's record are added. The level for this target
 * goes to the low half of $E1AE, and four times one more than it is the count of blows. Both Mana Magic
 * timers are cleared, whoever the target is.
 * WAITS: no.
 * Entry: the element's bit; the target's offset at $0385. Exit: only the high byte means anything, that of
 * the ailments.
 */
u16 MagicSaber(u8 element)
{
    enum { RULES_PAGE = 0x0300, SPELL_AILMENTS = 0x2ADD };
    u16 target = rd16(rules_second);
    u16 caster, ailments;
    u8 level;

    wr8(actor_weapon_magic_left + target, 0);
    (void)StatusActorUpdate(target, 0, RULES_PAGE);     /* Y only comes back from it, and is put back here */
    caster = strength_without_element(target).y;
    wr8(actor_weapon_elements + target, element | rd8(actor_weapon_elements + target));
    wr16(mana_magic_timers, 0);
    ailments = rd16(rd24(spell_pointer) + SPELL_AILMENTS);
    ailments |= rd16(actor_weapon_ailments + target);
    wr16(actor_weapon_ailments + target, ailments);
    MagicShareLevel(caster);
    wr8(actor_weapon_magic_left + target, (u8)((rd8(magic_level) + 1) << 2));
    level = rd8(actor_weapon_magic + target) & 0xF0;
    level |= rd8(magic_level);
    wr8(actor_weapon_magic + target, level);
    return W(HI(ailments), level);
}

/*
 * @routine C8:EB04 MagicSpeedUp
 * WHAT IT DOES: Raises the target's hit and evade for a time.
 * HOW: Their two pairs of bits in $E1B0 become 1; the time is a quarter of the spell's strength.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicSpeedUp(void)
{
    u16 target = rd16(rules_second);
    u16 done = strength_without_element(target).a;
    u8 time;

    wr8(actor_magic + target, (rd8(actor_magic + target) & (0xFF ^ (HIT | EVADE))) | HIT_UP | EVADE_UP);
    time = rd8(rules_effect_time);
    wr8(actor_evade_magic_time + target, time);
    wr8(actor_hit_magic_time + target, time);
    return done;
}

/*
 * @routine C8:EB20 MagicDefenceUp
 * WHAT IT DOES: Raises the target's defence for a time.
 * HOW: The two lowest bits of $E1B0 become 1; the time is a quarter of the spell's strength.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicDefenceUp(void)
{
    u16 target = rd16(rules_second);
    u16 done = strength_without_element(target).a;

    wr8(actor_magic + target, (rd8(actor_magic + target) & (0xFF ^ DEFENCE)) | DEFENCE_UP);
    wr8(actor_defence_magic_time + target, rd8(rules_effect_time));
    return done;
}

/*
 * @routine C8:EBB3 MagicHeal
 * WHAT IT DOES: Gives the target hit points.
 * HOW: The spell's whole strength is added to the healing that waits.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: the healing that now waits; only the high byte is wanted.
 */
u16 MagicHeal(void)
{
    u16 target = rd16(rules_second);
    u16 healing;

    (void)strength_without_element(target);
    healing = rd16(actor_healing + target);
    healing = (u16)(healing + rd16(magic_strength));
    wr16(actor_healing + target, healing);
    return healing;
}

/*
 * @routine C8:EC00 MagicAnalyze
 * WHAT IT DOES: Looks into the target: tells an actor's values, or notices the trap in a chest.
 * HOW: An actor's values go to the messages. For a chest the low half of the second byte of its drop record
 * is the trap's level; if the spell's level reaches it $E184 is set to $FF, for the one who opens it.
 * WAITS: no.
 * Entry: only A's high byte means anything; the target's offset at $0385. Exit: only the high byte means
 * anything.
 */
u16 MagicAnalyze(u16 a)
{
    enum { CHEST = 0xEA, DROP_LENGTH = 5 };
    u16 target = rd16(rules_second);
    u8 kind = rd8(object_body_kind + target);
    u16 record;
    u8 trap;

    if (kind != CHEST) {
        return TextSayAnalyzed(W(HI(a), kind), target);
    }
    wr8(WRMPYA, rd8(actor_drop_number + target));
    wr8(WRMPYB, DROP_LENGTH);
    record = rd16(RDMPYL);
    trap = rd8(drop_lock_and_trap + record) & 0x0F;
    if (trap <= rd8(magic_level)) {
        wr8(object_hit_points_most + rd16(rules_second), 0xFF);
    }
    return record;
}

/*
 * @routine C8:ECB5 MagicMoonBoost
 * WHAT IT DOES: Raises the target's attack and lowers its evade for a time.
 * HOW: The bits of the two in $E1B0 become 1 and 2; the time is a quarter of the spell's strength.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicMoonBoost(void)
{
    u16 target = rd16(rules_second);
    u16 done = strength_without_element(target).a;
    u8 time;

    wr8(actor_magic + target, (rd8(actor_magic + target) & (0xFF ^ (ATTACK | EVADE))) | ATTACK_UP | EVADE_DOWN);
    time = rd8(rules_effect_time);
    wr8(actor_attack_magic_time + target, time);
    wr8(actor_evade_magic_time + target, time);
    return done;
}

/*
 * @routine C8:ECD1 MagicMoonEnergy
 * WHAT IT DOES: Gives the target a number of blows that are sure to be critical.
 * HOW: One more than the level for this target goes to the high half of $E1AE.
 * WAITS: no.
 * Entry: the caster's record, the target's offset at $0385. Exit: nothing.
 */
void MagicMoonEnergy(u16 caster)
{
    u16 target = rd16(rules_second);
    u8 magic;

    MagicShareLevel(caster);
    wr8(rules_scratch, (u8)((rd8(magic_level) + 1) << 4));
    magic = rd8(actor_weapon_magic + target) & 0x0F;
    magic |= rd8(rules_scratch);
    wr8(actor_weapon_magic + target, magic);
}

/* Starts one of the two timers of the Mana Magic, if the first character has a sword in hand. */
static u16 mana_magic(u16 a, u32 timer)
{
    enum { SWORD = 1 };
    u16 target = rd16(rules_second);
    u16 done;

    if (rd8(actor_weapon_in_hand + 1) != SWORD) {
        return a;
    }
    wr8(actor_weapon_magic_left, 0);
    done = strength_without_element(target).a;
    wr8(timer, rd8(rules_effect_time));
    return done;
}

/*
 * @routine C8:ECEA MagicManaFirst
 * WHAT IT DOES: The first half of the Mana Magic, the one that goes by intelligence.
 * HOW: Only with a sword in the first character's hand. Other magic on it ends, and the first timer gets a
 * quarter of the spell's strength.
 * WAITS: no.
 * Entry: only A's high byte means anything; the target's offset at $0385. Exit: only the high byte means
 * anything.
 */
u16 MagicManaFirst(u16 a)
{
    return mana_magic(a, mana_magic_timers);
}

/*
 * @routine C8:ED68 MagicManaSecond
 * WHAT IT DOES: The second half of the Mana Magic, the one that goes by wisdom.
 * HOW: As the first, with the second timer.
 * WAITS: no.
 * Entry: only A's high byte means anything; the target's offset at $0385. Exit: only the high byte means
 * anything.
 */
u16 MagicManaSecond(u16 a)
{
    return mana_magic(a, mana_magic_timers + 1);
}

/*
 * @routine C8:ED53 MagicWall
 * WHAT IT DOES: Puts a wall around the target that throws spells back.
 * HOW: Bit 6 of $E1B1, and at $E1B8 the number of spells it holds against: the level for this target plus 2.
 * WAITS: no.
 * Entry: the caster's record, the target's offset at $0385. Exit: nothing.
 */
void MagicWall(u16 caster)
{
    u16 target = rd16(rules_second);

    MagicShareLevel(caster);
    set8(actor_shields + target, 0x40);
    wr8(actor_wall_count + target, (u8)(rd8(magic_level) + 2));
}

/*
 * @routine C8:EEB7 MagicBarrier
 * WHAT IT DOES: Puts a barrier around the target that takes damage in its place.
 * HOW: Bit 4 of $E1B1. It takes as much as the spell's strength, but not more than the target's most hit
 * points, and off each blow half the target's defence divided by the number of targets.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: what the barrier can take; only the high byte is wanted.
 */
u16 MagicBarrier(void)
{
    u16 target = rd16(rules_second);
    u16 caster = strength_without_element(target).y;
    u16 points;

    set8(actor_shields + target, 0x10);
    wr16(WRDIVL, rd16(actor_defence + target) >> 1);
    wr8(WRDIVB, rd8(object_spell_target_count + caster));
    points = rd16(object_hit_points_most + target);
    if (points < rd16(magic_strength)) {
        wr16(magic_strength, points);
    }
    points = rd16(magic_strength);
    wr16(actor_wall_points + target, points);
    wr8(actor_wall_strength + target, rd8(RDDIVL));
    return points;
}
