/* The rules for spells: casting, the level, the skill that grows by it, the wall that throws a spell back. */
#include "som.h"

/*
 * What the routines of this file share, on the rules' direct page:
 *   $0383    the caster's record offset, $0385 the target's, $0381 the target's number
 *   $039D    the level of the magic, $039E the points towards the next one
 *   $03CC    record offset plus number of the spirit, for the fields kept for each spirit
 */
enum { CHARACTER = 0x80 };      /* in $E1FB of a record */
enum { TOP_LEVEL = 8 };

/* How far apart two places are along one line. */
static u16 distance(u16 a, u16 b)
{
    u16 way = (u16)(a - b);
    return way & 0x8000 ? (u16)-way : way;
}

/* The spell does its work on the target. */
static struct r_a8_x16 spell_lands(void)
{
    u16 target = rd16(rules_second);
    u16 caster = rd16(rules_first);
    MagicSpellWorks(caster, target);
    return (struct r_a8_x16){ 0, 0 };
}

/* The target is among those the caster aimed at. */
static bool was_aimed_at(u16 caster)
{
    u8 number = (u8)(rd8(rules_second_number) + 1);

    for (u16 i = 0; i < 3; i++) {
        if (number == rd8(actor_spell_targets + (u16)(caster + i))) {
            return true;
        }
    }
    return false;
}

/* One who can take a spell that was thrown back: in play, on a map with fights, without
   bit 7 of $E191 and bits 4 and 5 of $E1FB, and less than 240 dots away, both ways added. */
static bool can_take_spell(u16 who)
{
    if (rd8(object_state + who) != 1 || (rd8(actor_condition_now + 1 + who) & 0x80) || (rd8(actor_marks + who) & 0x30)
        || !(rd8(map_has_fights) & 0x80)) {
        return false;
    }
    u16 across = rd16(object_x + who);
    wr16(rules_scratch_third, distance(across, rd16(rules_scratch_fifth)));
    u16 down = rd16(object_y + who);
    down = distance(down, rd16(ended_ailments_or_spell_y));
    wr16(spell_way_down, down);
    return (u16)(down + rd16(rules_scratch_third)) < 240;
}

/*
 * @routine D0:4C82 MagicSpellReach
 * WHAT IT DOES: A spell reaches its target: it does its work, or the wall around the target
 * throws it back at somebody else.
 * HOW: A character with bit 7 of $E191 set gets bit 3 of $E1B1 first. Bit 6 of $E1B1 is the
 * wall. It does not help against spells $20, $23 and $26, nor when the target is not one of
 * those aimed at, so that a spell comes back only once. Each time takes one off $E1B8; at 0
 * the wall is gone. The new target is of the other side, the first that can take the spell,
 * in one of four orders picked by chance from a table with 8 bytes for each. If there is
 * none the spell lands after all. $03CD is counted on by 2 for each one looked at, though
 * nothing here uses it.
 * WAITS: no.
 * Entry: the caster's record, the target's. Exit: a $FF and in x the new target's record
 * when the spell was thrown back, else 0 in both.
 */
struct r_a8_x16 MagicSpellReach(u16 first, u16 second)
{
    enum { WALL = 0x40, FIRST_HERO = 0, FIRST_ENEMY = 0x600 };
    struct r_a16_x16_y16 pair = StatusTakePairFar(first, second);
    u16 target = pair.x;
    u16 caster = pair.y;

    if ((rd8(actor_marks + target) & CHARACTER) && (rd8(actor_condition_now + 1 + target) & 0x80)) {
        set8(actor_shields + target, 0x08);
    }
    if (!(rd8(actor_shields + target) & WALL)) {
        return spell_lands();
    }
    u8 spell = rd8(object_cast_spell + caster);
    if (spell == 0x20 || spell == 0x23 || spell == 0x26 || !was_aimed_at(caster)) {
        return spell_lands();
    }

    target = rd16(rules_second);
    if (dec8(actor_wall_count + target) == 0) {
        clear8(actor_shields + target, WALL);
    }
    u16 side = rd8(actor_marks + target) & CHARACTER ? FIRST_ENEMY : FIRST_HERO;
    wr8(rules_count, 3);
    u8 chance = StatusRandomByteFar();
    wr16(rules_first_factor, side);
    wr16(rules_second_factor, (u16)((chance & 3) << 3));
    wr16(rules_scratch_fifth, rd16(object_x + target));
    wr16(ended_ailments_or_spell_y, rd16(object_y + target));
    do {
        u16 other = rd16(wall_target_orders + rd16(rules_second_factor));
        other = (u16)(other + rd16(rules_first_factor));
        if (can_take_spell(other)) {
            TextSayMagicRepelled();
            return (struct r_a8_x16){ 0xFF, other };
        }
        inc8(rules_place + 1);
        inc8(rules_place + 1);
        inc8(rules_second_factor);
        inc8(rules_second_factor);
    } while (dec8(rules_count) != 0);
    return spell_lands();
}

/*
 * @routine D0:4D9E MagicSpellCast
 * WHAT IT DOES: An actor casts its spell: the level is settled and the magic points are looked at.
 * HOW: The three places for those the spell has reached are emptied with $FF. The spell's
 * number is given to the multiplier with 64, the size of a spell's record; the code that
 * goes on reads the product, finds the cost and answers.
 * WAITS: no.
 * Entry: the caster's record, the target's, and the caller's direct page, which has no
 * use. Exit: as the code that takes the cost leaves them.
 */
struct r_a16_x8_y8 MagicSpellCast(u16 first, u16 second, u16 dp)
{
    enum { SPELL_SIZE = 64 };

    (void)dp;
    u16 kept = StatusTakePairFar(first, second).y;
    u16 caster = rd16(rules_first);
    wr8(actor_spell_reached + caster, 0xFF);
    wr8(actor_spell_reached + 1 + caster, 0xFF);
    wr8(actor_spell_reached + 2 + caster, 0xFF);
    kept = MagicTakeLevel(kept);
    MagicSetSpellLevel(rd16(rules_first));
    caster = rd16(rules_first);
    wr8(WRMPYA, rd8(object_cast_spell + caster));
    wr8(WRMPYB, SPELL_SIZE);
#if JP
    return StatusSpellAfford(LO(kept));
#else
    return StatusSpellCost(LO(kept));
#endif
}

/*
 * @routine D0:4DCD MagicSkillGain
 * WHAT IT DOES: Gives a character skill points for a spell, and at 100 the next level with that
 * spirit, with a message and a sound.
 * HOW: Only below the limit at $7E:CFFC, where 8 stands for 9. A spell is worth 9 less the
 * level, half of that on a map without fights. At level 8 the points stop at 99. Else they
 * start at 0 again and the level goes up: it is half a byte at $E1C4, the even spirits'
 * in the high half. The message changes $03CC and $03A8, which are put back after it.
 * WAITS: as the sound code does.
 * Entry: the caster's record. Exit: nothing.
 */
void MagicSkillGain(u16 who)
{
    enum { FULL = 100, LEVEL_UP_SOUND = 0xCF };

    if (!(rd8(actor_marks + who) & CHARACTER)) {
        return;
    }
    who = MagicTakeLevel(who);
    u8 limit = rd8(event_flags + 252);
    if (limit == TOP_LEVEL) {
        limit++;
    }
    wr8(rules_scratch_second, limit);
    u8 level = rd8(magic_level);
    if (level >= rd8(rules_scratch_second)) {
        wr8(rules_scratch_third, rd8(rules_skill_points));
    } else {
        wr8(rules_scratch_fifth, (u8)(9 - rd8(magic_level)));
        if (!(rd8(map_has_fights) & 0x80)) {
            wr8(rules_scratch_fifth, rd8(rules_scratch_fifth) >> 1);
        }
        wr8(rules_place, rd8(actor_spell_spirit + who));
        u8 points = rd8(actor_magic_skill_points + rd16(rules_place));
        wr8(rules_skill_points, points);
        points = (u8)(points + rd8(rules_scratch_fifth));
        wr8(rules_scratch_third, points);
        if (points >= FULL) {
            if (rd8(magic_level) == TOP_LEVEL) {
                wr8(rules_scratch_third, FULL - 1);
            } else {
                wr8(rules_scratch_third, 0);
                inc8(magic_level);
                u8 spirit = rd8(actor_spell_spirit + rd16(rules_first));
                wr8(rules_place, spirit >> 1);
                u16 pair = rd16(rules_place);
                u8 levels = rd8(actor_magic_skills + pair);
                wr8(actor_magic_skills + pair, (u8)(levels + (spirit & 1 ? 0x01 : 0x10)));

                points = rd8(rules_scratch_third);
                TextSayMagicSkillUp(rd16(rules_first));
                StatusPlaySoundFar(LEVEL_UP_SOUND);
                wr16(rules_place, pair);
                wr8(rules_scratch_third, points);
            }
        }
    }

    who = rd16(rules_first);
    wr8(rules_place, rd8(actor_spell_spirit + who));
    u16 place = rd16(rules_place);
    wr8(actor_magic_skill_points + place, rd8(rules_scratch_third));
}

/*
 * @routine D0:4E6E MagicTakeLevel
 * WHAT IT DOES: Looks up the level of an actor's magic and the points towards the next.
 * HOW: An enemy has one of each. A character has them for each spirit, the points a byte
 * and the level half a byte, the even spirits' in the high half. The low byte of a record's
 * offset is 0, so the spirit's number is written over it to reach the field.
 * WAITS: no.
 * Entry: the actor's record; for a character it is also at $0383. Exit: that record.
 */
u16 MagicTakeLevel(u16 who)
{
    if (!(rd8(actor_marks + who) & CHARACTER)) {
        wr8(magic_level, rd8(actor_magic_skills + who));
        wr8(rules_skill_points, rd8(actor_magic_skill_points + who));
        return who;
    }

    who = rd16(rules_first);
    wr16(rules_place, who);
    wr8(rules_place, rd8(actor_spell_spirit + who));
    wr8(rules_skill_points, rd8(actor_magic_skill_points + rd16(rules_place)));
    u8 spirit = rd8(rules_place);
    wr8(rules_place, spirit >> 1);
    wr8(rules_first_factor, rd8(actor_magic_skills + rd16(rules_place)));
    if (!(spirit & 1)) {
        for (int i = 0; i < 4; i++) {
            wr8(rules_first_factor, rd8(rules_first_factor) >> 1);
        }
    }
    wr8(magic_level, rd8(rules_first_factor) & 0x0F);
    return rd16(rules_first);
}

/*
 * @routine D0:4EAC MagicSetSpellLevel
 * WHAT IT DOES: Settles the level a spell is cast with.
 * HOW: It is the caster's level. For one with bit 7 or 6 of $E1FB set, level 8 only comes by
 * chance: a number from 1 to 128 must be below the points at $039E, else it is 7.
 * WAITS: no.
 * Entry: the caster's record, the level at $039D. Exit: nothing.
 */
void MagicSetSpellLevel(u16 who)
{
    bool by_chance = (rd8(actor_marks + who) & 0xC0) != 0;
    u8 level = rd8(magic_level);

    if (by_chance && level == TOP_LEVEL) {
        u8 chance = (u8)((StatusRandomByteFar() >> 1) + 1);
        bool best = chance < rd8(rules_skill_points);
        level = rd8(magic_level);
        if (!best) {
            level--;
        }
    }
    wr8(actor_spell_level + who, level);
}
