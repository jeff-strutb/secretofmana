/* What every spell goes through when it reaches a target: cost, strength, and what stands against it. */
#include "som.h"

enum {
    /* The spell's record of 64 bytes in bank $D0, by the pointer at $03DC. */
    SPELL_BANK = 0xD0, SPELL_LENGTH = 64,
    SPELL_POWER = 0x2ADA, SPELL_HIT = 0x2ADB, SPELL_ELEMENT = 0x2ADC,
    SPELL_AILMENTS = 0x2ADD, SPELL_COST = 0x2ADF
};

enum {
    TARGETS = 3,                /* a spell reaches three at the most */
    SPELL_REVIVER = 0x21,       /* the one spell for the dead */
    CHEST = 0xEA,               /* $E180 */
    DEAD = 0x80,                /* $E191 */
    IS_HERO = 0x80,             /* $E1FB */
    ENDS_FIGHT = 0x40,
    WAITS_FOR_SPELL = 0x10,
    NOBODY = 0xFF,
    REST = 16,                  /* turns in which nothing is worked in */
    MOST = 99,
    MOST_WORD = 999
};

/* One byte of the spell's record. */
static u8 spell_byte(u16 field)
{
    return rd8(rd24(spell_pointer) + field);
}

/* Whether the spell has reached the target before. */
static bool already_reached(u16 caster, u8 target_number)
{
    for (u16 i = 0; i < TARGETS; i++) {
        if (rd8(actor_spell_reached + caster + i) == target_number) {
            return true;
        }
    }
    return false;
}

/* Whether a target may be touched by the spell at all: neither may be dead, but for the target there are
   exceptions. */
static bool can_be_reached(u16 target, u16 caster)
{
    if (rd8(actor_condition_now + 1 + caster) & DEAD) {
        return false;
    }
    if (rd8(actor_marks + target) & WAITS_FOR_SPELL) {
        return true;
    }
    if (rd8(object_cast_spell + caster) == SPELL_REVIVER) {
        return true;
    }
    if (rd8(object_body_kind + target) == CHEST) {
        return true;
    }
    return !(rd8(actor_condition_now + 1 + target) & DEAD);
}

/*
 * @routine C8:E6D4 MagicSpellWorks
 * WHAT IT DOES: What a spell does to one actor it has reached. The first time the caster also pays for it.
 * HOW: The spell's number times 64 gives its record in bank D0. While all three places for actors already
 * reached ($E172) have their top bit set, the spell is paid for; the points do not go under 0. The target's
 * number is then put in the first free place; one that is there already, or no free place, ends it. A dead
 * caster ends it too, and a dead target unless the spell is the reviving one or the target is a chest. A
 * target that waits for a spell does nothing but mark the caster's player at $00D9. For a target whose death
 * ends the fight the spell's number goes to $E00A. Damage a character still had to take is forgotten on both
 * sides. The strength is the caster's own, for a character the spell's. Then the spell's own routine runs by
 * the spell's number, and the bits of $E1B0 that are new are told in messages.
 * WAITS: no.
 * Entry: the caster's record and the target's. Exit: nothing.
 */
void MagicSpellWorks(u16 first, u16 second)
{
    struct r_a16_x16_y16 pair = StatusTakePairFar(first, second);
    u16 target = pair.x, caster = pair.y;
    u16 place, done, index;
    u8 number, left, magic_before, magic_new;

    wr8(actor_rest + target, REST);
    wr8(actor_rest + caster, REST);
    wr8(WRMPYA, rd8(object_cast_spell + caster));
    wr8(WRMPYB, SPELL_LENGTH);
    wr16(spell_pointer, rd16(RDMPYL));
    wr8(spell_pointer + 2, SPELL_BANK);

    if ((rd8(actor_spell_reached + caster) & 0x80) && (rd8(actor_spell_reached + 1 + caster) & 0x80)
        && (rd8(actor_spell_reached + 2 + caster) & 0x80)) {
        MagicSkillGain(caster);
        left = spell_byte(SPELL_COST);
        caster = rd16(rules_first);
        wr8(rules_scratch, left);
        left = rd8(object_magic_points + caster);
        left = (u8)(left - rd8(rules_scratch));
        if (left & 0x80) {
            left = 0;
        }
        wr8(object_magic_points + caster, left);
    }

    wr8(magic_ability, 0);
    wr8(rules_ailments_given, 0);
    wr8(rules_ailments_given + 1, 0);
    caster = rd16(rules_first);
    wr8(magic_level, rd8(actor_spell_level + caster));
    number = rd8(rules_second_number);
    if (already_reached(caster, number)) {
        return;
    }
    place = 0;
    while (!(rd8(actor_spell_reached + caster + place) & 0x80)) {
        place++;
        if (place == TARGETS) {
            return;
        }
    }
    wr8(actor_spell_reached + caster + place, rd8(rules_second_number));

    target = rd16(rules_second);
    if (!can_be_reached(target, caster)) {
        return;
    }
    wr8(actor_killer + target, rd8(rules_first_number));
    wr8(actor_attacker + target, NOBODY);

    if (rd8(actor_marks + target) & WAITS_FOR_SPELL) {
        u8 player = rd8(object_player + caster);
        if (player != 0) {
            player--;
            if (player == 3) {
                player--;
            }
            set8(player_hero_bits + player, 0x80);
        }
        return;
    }
    if (rd8(actor_marks + target) & ENDS_FIGHT) {
        wr8(object_stun + target, rd8(object_cast_spell + caster));
    }
    if (rd8(actor_marks + target) & IS_HERO) {
        wr8(actor_damage + target, 0);
        wr8(actor_damage + 1 + target, 0);
    }
    if (rd8(actor_marks + caster) & IS_HERO) {
        wr8(actor_damage + caster, 0);
        wr8(actor_damage + 1 + caster, 0);
    }

    MagicTakeAbility(caster);
    if (rd8(actor_marks + caster) & IS_HERO) {
        wr8(rules_strength, spell_byte(SPELL_POWER));
    }
    if (rd8(object_spell_target_count + caster) == 0) {
        return;
    }
    magic_before = rd8(actor_magic + target);
    index = (u8)(rd8(object_cast_spell + caster) << 1);
    done = MagicSpellEffectTable(index, index, caster);
    target = rd16(rules_second);
    magic_new = (u8)~magic_before & rd8(actor_magic + target);
    TextSayStrengthChanges(target, W(HI(done), magic_new));
}

/*
 * @routine C8:E855 MagicTakeAbility
 * WHAT IT DOES: Picks the ability the spell goes by: intelligence, or wisdom.
 * HOW: The spirits have six spells each, the first three by intelligence, the other three by wisdom. The
 * hardware divides the number by 6 and what is left tells. An enemy's own strength for each of the two kinds
 * is taken with it.
 * WAITS: no.
 * Entry: the caster's record. Exit: nothing; the ability at $0391, the strength at $0396.
 */
void MagicTakeAbility(u16 caster)
{
    enum { SPELLS_OF_SPIRIT = 6, BY_WISDOM = 3 };

    wr8(WRDIVL, rd8(object_cast_spell + caster));
    wr8(WRDIVH, 0);
    wr8(WRDIVB, SPELLS_OF_SPIRIT);
    if (rd8(RDMPYL) >= BY_WISDOM) {
        wr8(rules_strength, rd8(actor_magic_forces + 1 + caster));
        wr8(magic_ability, rd8(actor_wisdom + caster));
        return;
    }
    wr8(magic_ability, rd8(actor_intelligence + caster));
    wr8(rules_strength, rd8(actor_magic_forces + caster));
}

/*
 * @routine C8:E88E MagicGiveAilments
 * WHAT IT DOES: Gives the target the ailments of the spell.
 * HOW: Puts the word of the spell's record down as the ailments just given and lets the common rule work
 * them in.
 * WAITS: no.
 * Entry: the target's record. Exit: only the high byte means anything, as the rule leaves it.
 */
u16 MagicGiveAilments(u16 target)
{
    u16 ailments = rd16(rd24(spell_pointer) + SPELL_AILMENTS);
    u16 caster = rd16(rules_first);

    wr16(rules_ailments_given, ailments);
    return StatusAilmentsEnforce(target, caster).a;
}

/*
 * @routine C8:E8A0 MagicElement
 * WHAT IT DOES: Finds what the spell's element does to the target.
 * HOW: One bit is looked for among the elements the target resists, then among those that hurt it.
 * WAITS: no.
 * Entry: the target's record. Exit: nothing; $038F has 1, 2 or 4: half, whole or double.
 */
void MagicElement(u16 target)
{
    enum { HALF = 1, WHOLE = 2, DOUBLE = 4 };
    u8 element = spell_byte(SPELL_ELEMENT);

    if (element & rd8(actor_resisted_elements + 1 + target)) {
        wr8(magic_element_factor, HALF);
    } else if (element & rd8(actor_weak_elements + 1 + target)) {
        wr8(magic_element_factor, DOUBLE);
    } else {
        wr8(magic_element_factor, WHOLE);
    }
}

/*
 * @routine C8:E8C0 MagicStrength
 * WHAT IT DOES: Works out how strong the spell comes down on one target.
 * HOW: First the target's defence. The hit percentage is the spell's plus a quarter of the ability, 99 at the
 * most. Strength plus ability (kept to a byte) times the spell's level plus 2, halved, is the base, 999 at
 * the most. If a roll of 0 to 100 is under the percentage the square of $E1E6 and a random part of up to a
 * sixteenth are added; else only that percentage of the base is left. Then the element's factor, in halves,
 * by adding, and the whole is shared among the number of targets, 999 at the most.
 * WAITS: no.
 * Entry: the target's record; the ability at $0391, strength at $0396, level at $039D, factor at $038F.
 * Exit: A, a quarter of the result, whose high byte alone is wanted; Y, the caster's record. The result is
 * at $0389 and $0396, a quarter of it at $039C.
 */
struct r_a16_y16 MagicStrength(u16 target)
{
    enum { ROLL = 101 };
    u16 caster, value;
    u8 part;

    MagicDefence(target);
    wr8(magic_hit_percent, rd8(magic_ability) >> 2);
    part = spell_byte(SPELL_HIT);
    caster = rd16(rules_first);
    part = (u8)(part + rd8(magic_hit_percent));
    if (part >= MOST) {
        part = MOST;
    }
    wr8(magic_hit_percent, part);

    part = rd8(rules_strength);
    part = (u8)(part + rd8(magic_ability));
    wr8(rules_second_factor, part);
    wr8(rules_second_factor + 1, 0);
    wr8(rules_first_factor, (u8)(rd8(magic_level) + 2));
    StatusMultiplyFar();
    value = rd16(rules_place) >> 1;
    if (value >= MOST_WORD) {
        value = MOST_WORD;
    }
    wr16(magic_strength, value);

    part = StatusRandomBelowFar(ROLL);
    if (part < rd8(magic_hit_percent)) {
        part = rd8(actor_extra_force + caster);
        wr8(WRMPYA, part);
        wr8(WRMPYB, part);
        value = rd16(RDMPYL);
        value = (u16)(value + rd16(magic_strength));
        wr16(magic_strength, value);
        value = StatusRandomBelowFar((u8)(value >> 4));
        value = (u16)(value + rd16(magic_strength));
        wr16(magic_strength, value);
    } else {
        wr16(rules_scratch_third, rd16(magic_strength));
        wr8(rules_scratch_second, rd8(magic_hit_percent));
        StatusPercentOfFar();
        wr16(magic_strength, rd16(rules_scratch));
    }

    wr16(rules_scratch, rd16(magic_element_factor) & 0x00FF);
    value = 0;
    do {
        value = (u16)(value + rd16(magic_strength));
    } while (dec16(rules_scratch) != 0);
    wr16(WRDIVL, value >> 1);
    wr8(WRDIVB, rd8(object_spell_target_count + caster));
    value = rd16(RDDIVL);
    if (value >= MOST_WORD) {
        value = MOST_WORD;
    }
    wr16(magic_strength, value);
    wr16(rules_strength, value);
    value >>= 2;
    wr8(rules_effect_time, LO(value));
    return (struct r_a16_y16){ value, caster };
}

/*
 * @routine C8:E990 MagicDefence
 * WHAT IT DOES: Works out an actor's defence against this spell.
 * HOW: If a roll of 0 to 100 is under his evade percentage against magic it is his defence and a random part
 * of up to a sixteenth, 999 at the most. Else it is that percentage of five quarters of his defence.
 * WAITS: no.
 * Entry: the actor's record. Exit: nothing; the defence is at $0394.
 */
void MagicDefence(u16 target)
{
    enum { ROLL = 101 };
    u16 defence;
    u8 roll = StatusRandomBelowFar(ROLL);

    if (roll < rd8(actor_magic_evade_percent + target)) {
        defence = rd16(actor_magic_defence + target);
        defence = StatusRandomBelowFar((u8)(defence >> 4));
        defence = (u16)(defence + rd16(actor_magic_defence + target));
        if (defence >= MOST_WORD) {
            defence = MOST_WORD;
        }
        wr16(magic_defence, defence);
        return;
    }
    defence = rd16(actor_magic_defence + target) >> 2;
    defence = (u16)(defence + rd16(actor_magic_defence + target));
    wr16(rules_scratch_third, defence);
    wr8(rules_scratch_second, rd8(actor_magic_evade_percent + target));
    StatusPercentOfFar();
    wr16(magic_defence, rd16(rules_scratch));
}

/*
 * @routine C8:E9DF MagicDealDamage
 * WHAT IT DOES: Gives the target the spell's damage.
 * HOW: Strength less defence, 1 at the least, is added to the damage that waits to be worked in.
 * WAITS: no.
 * Entry: the target's record. Exit: the damage that now waits, of which only the high byte is wanted.
 */
u16 MagicDealDamage(u16 target)
{
    u16 damage = rd16(magic_strength);

    damage = (u16)(damage - rd16(magic_defence));
    if ((damage & 0x8000) || damage == 0) {
        damage = 1;
    }
    wr16(magic_strength, damage);
    damage = (u16)(damage + rd16(actor_damage + target));
    wr16(actor_damage + target, damage);
    return damage;
}

/*
 * @routine C8:EA69 MagicShareLevel
 * WHAT IT DOES: Shares the spell's level among its targets.
 * HOW: The hardware divides; what is left over is dropped.
 * WAITS: no.
 * Entry: the caster's record. Exit: nothing; the share is at $039D, where the level was.
 */
void MagicShareLevel(u16 caster)
{
    wr8(WRDIVH, 0);
    wr8(WRDIVL, rd8(magic_level));
    wr8(WRDIVB, rd8(object_spell_target_count + caster));
    wr8(magic_level, rd8(RDDIVL));
}
