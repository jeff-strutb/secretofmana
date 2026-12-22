/* The spells that end what others have done: the cure, the reviver, and the one that takes magic off. */
#include "som.h"

enum {
    DOUBLE = 4,                 /* the element's factor where no element counts */
    HIGHEST_LEVEL = 8,
    SURE_LEVEL = 4              /* from this level on it cannot fail with a single target */
};

/* Whether the spell ends everything at once; its level is at $039D. */
static bool ends_everything(u16 caster)
{
    u8 level = rd8(magic_level);

    if (level == HIGHEST_LEVEL) {
        return true;
    }
    return level >= SURE_LEVEL && rd8(object_spell_target_count + caster) == 1;
}

/* Makes a timer shorter by what is at $03A4; it keeps 1, so that its end is still noticed. */
static void shorten(u32 timer)
{
    u8 left = rd8(timer);
    u8 off = rd8(rules_scratch);

    left = left > off ? (u8)(left - off) : 1;
    wr8(timer, left);
}

/* A count less what is at $03A4; a result with its top bit set becomes 0. */
static void count_off(u32 count)
{
    u8 left = rd8(count);

    left = (u8)(left - rd8(rules_scratch));
    if (left & 0x80) {
        left = 0;
    }
    wr8(count, left);
}

/*
 * @routine C8:E9FC MagicCureAilments
 * WHAT IT DOES: Cures the target's ailments, or makes them end sooner.
 * HOW: Tiny size goes at once. At level 8, or from 4 up with one target, all timers become 1 and the ailments
 * are cleared but for bits 10 and 15. Else each of the five timers loses a quarter of the spell's strength,
 * and bit 2 of $E1B1 asks for a message if an ailment is left.
 * WAITS: no.
 * Entry: the target's record and the caster's; the level at $039D, the strength at $0396. Exit: the target's
 * record.
 */
u16 MagicCureAilments(u16 target, u16 caster)
{
    enum { TIMERS = 5, TINY = 0x02, KEPT = 0x8400, CURE_TRIED = 0x04 };

    clear8(actor_condition_now + 1 + target, TINY);
    if (ends_everything(caster)) {
        for (u16 i = 0; i < TIMERS; i++) {
            wr8(actor_ailment_timers + target + i, 1);
        }
        wr16(actor_condition_now + target, rd16(actor_condition_now + target) & KEPT);
        return target;
    }
    wr8(rules_scratch, LO(rd16(rules_strength) >> 2));
    wr8(rules_count, TIMERS);
    do {
        shorten(actor_ailment_timers + target);
        target++;
    } while (dec8(rules_count) != 0);
    target = rd16(rules_second);
    set8(actor_shields + target, CURE_TRIED);
    return target;
}

/*
 * @routine C8:EB9F MagicRemedy
 * WHAT IT DOES: The water spirit's cure for ailments.
 * HOW: Strength, level for each target, the cure; then the players' controller setups again, since a
 * confused character's directions may be right once more.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicRemedy(void)
{
    u16 target = rd16(rules_second);
    u16 caster;

    wr8(magic_element_factor, DOUBLE);
    caster = MagicStrength(target).y;
    MagicShareLevel(caster);
    (void)MagicCureAilments(target, caster);
    return StatusPadsTurnFar().a;
}

/*
 * @routine C8:ED04 MagicRevive
 * WHAT IT DOES: Brings a dead character back.
 * HOW: Only for a character or one whose death ends the fight. Cures the ailments, takes death away and sets
 * the healing to the spell's strength divided by 9 less the level for this target. With no hit points left he
 * gets one, and damage that waited is forgotten.
 * WAITS: no.
 * Entry: only A's high byte means anything; the target's offset at $0385. Exit: the hit points before; only
 * the high byte is wanted.
 */
u16 MagicRevive(u16 a)
{
    enum { HERO_OR_LAST = 0xC0, DEAD = 0x80 };
    u16 target = rd16(rules_second);
    u16 caster, points;

    if (!(rd8(actor_marks + target) & HERO_OR_LAST)) {
        return a;
    }
    wr8(magic_element_factor, DOUBLE);
    caster = MagicStrength(target).y;
    MagicShareLevel(caster);
    target = MagicCureAilments(target, caster);
    clear8(actor_condition_now + 1 + target, DEAD);
    wr16(WRDIVL, rd16(magic_strength));
    wr8(WRDIVB, (u8)(9 - rd8(magic_level)));
    wr16(actor_healing + target, rd16(RDDIVL));
    points = rd16(object_hit_points + target);
    if (points == 0) {
        (void)inc16(object_hit_points + target);
    }
    wr16(actor_damage + target, 0);
    return points;
}

/*
 * @routine C8:EDCB MagicTakeOff
 * WHAT IT DOES: The shade's spell that takes magic off the target.
 * HOW: Damage of its own it does none, though its strength is worked out with the element. The charge is
 * cleared. At level 8, or from 4 up with one target, the four timers of $E1B0 become 1 and the counts of the
 * weapon's magic and of the wall 0. Else a quarter of the strength less half the target's defence against
 * magic comes off each timer (only the low byte of it), four times one more than the level off the weapon's
 * count and the level plus 2 off the wall's. A wall at 0 falls. A weapon without magic has the actor's values
 * worked out anew. A wall that still stands gets a message.
 * WAITS: no.
 * Entry: the target's offset at $0385. Exit: only the high byte means anything.
 */
u16 MagicTakeOff(void)
{
    enum { RULES_PAGE = 0x0300, LOOK_CHANGED = 0x04, HAS_WALL = 0x40 };
    u16 target = rd16(rules_second);
    struct r_a16_y16 strength;
    struct r_a16_x16_y16 values;
    u16 done;

    wr8(actor_charge + target, 0);
    MagicElement(target);
    strength = MagicStrength(target);
    done = strength.a;
    set8(actor_changes + target, LOOK_CHANGED);
    if (ends_everything(strength.y)) {
        wr8(actor_attack_magic_time + target, 1);
        wr8(actor_hit_magic_time + target, 1);
        wr8(actor_evade_magic_time + target, 1);
        wr8(actor_defence_magic_time + target, 1);
        wr8(actor_weapon_magic_left + target, 0);
        wr8(actor_wall_count + target, 0);
    } else {
        u16 against;

        wr16(rules_scratch, rd16(actor_magic_defence + target) >> 1);
        done = rd16(rules_strength) >> 2;
        against = rd16(rules_scratch);
        done = done >= against ? (u16)(done - against) : 0;
        wr8(rules_scratch, LO(done));
        shorten(actor_attack_magic_time + target);
        shorten(actor_hit_magic_time + target);
        shorten(actor_evade_magic_time + target);
        shorten(actor_defence_magic_time + target);
        target = rd16(rules_second);
        wr8(rules_scratch, (u8)((rd8(magic_level) + 1) << 2));
        count_off(actor_weapon_magic_left + target);
        wr8(rules_scratch, (u8)(rd8(magic_level) + 2));
        count_off(actor_wall_count + target);
    }

    if (rd8(actor_wall_count + target) == 0) {
        clear8(actor_shields + target, HAS_WALL);
    }
    if (rd8(actor_weapon_magic_left + target) == 0) {
        set8(actor_changes + target, LOOK_CHANGED);
        values = StatusActorUpdate(target, strength.y, RULES_PAGE);
        done = values.a;
        target = values.x;
    }
    if (rd8(actor_shields + target) & HAS_WALL) {
        done = TextSayNoWallUndo();
    }
    return done;
}
