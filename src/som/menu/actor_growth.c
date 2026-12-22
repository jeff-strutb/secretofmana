/* What the party learns from a beaten enemy: weapon skill and experience. */
#include "som.h"

enum {
    RULES_PAGE = 0x0300,        /* the rules' direct page */
    RECORD = 0x200,             /* bytes from one character's record to the next */
    MOST_SKILL = 8,
    MOST_LEVEL = 98,            /* as kept, one less than shown */
    IN_PLAY = 1,
    PARTY_CHANGED = 0x40,       /* $0380 */
    SOUND_SKILL_UP = 0xCE,
    SOUND_LEVEL_UP = 0xAF
};

/*
 * @routine C0:419C StatusSkillPercent
 * WHAT IT DOES: Turns the points of a weapon skill into a percentage of what the next level takes.
 * HOW: The points times 99, divided by the table's number for the skill's level. A character's levels are
 * kept two in a byte, the odd weapons in the low half. The table holds 99 for each level, so that the
 * points come out as they went in.
 * WAITS: no.
 * Entry: the points; the character's record offset, in X's high byte only; the weapon's number. Exit: the
 * percentage.
 */
u8 StatusSkillPercent(u16 points, u16 who, u16 weapon)
{
    u16 levels = W(HI(who), LO(weapon) >> 1);

    wr8(WRMPYA, LO(points));
    wr8(WRMPYB, 99);
    wr16(rules_scratch, weapon);
    wr8(rules_scratch_second, rd8(actor_weapon_skills + levels));
    if (!(rd8(rules_scratch) & 1)) {
        for (u8 bit = 0; bit < 4; bit++) {
            wr8(rules_scratch_second, rd8(rules_scratch_second) >> 1);
        }
    }
    wr16(WRDIVL, rd16(RDMPYL));
    wr8(WRDIVB, rd8(skill_points_needed + (rd8(rules_scratch_second) & 0x0F)));
    return rd8(RDDIVL);
}

/*
 * @routine C0:4358 StatusSkillForAll
 * WHAT IT DOES: Gives the three characters weapon skill points for a beaten enemy.
 * HOW: The points are 9 less the skill level of the one who beat it, half of that if his level is above the
 * enemy's. The attacker gets them first and the other two half. Without an attacker nobody gets any.
 * WAITS: as the sound code does.
 * Entry: the enemy's and the winner's record offsets. Exit: Y, the last character's offset, or the winner's.
 */
u16 StatusSkillForAll(u16 enemy, u16 winner)
{
    u8 attacker, level;
    u16 second, third;

    wr8(rules_scratch_second, (u8)(9 - rd8(actor_weapon_skill + winner)));
    level = rd8(actor_level + enemy);
    if (level < rd8(actor_level + winner)) {
        wr8(rules_scratch_second, rd8(rules_scratch_second) >> 1);
    }
    attacker = rd8(actor_attacker + enemy);
    if (attacker & 0x80) {
        return winner;
    }
    if (attacker == 0) {
        second = RECORD;
        third = 2 * RECORD;
    } else if (attacker != 2) {
        second = 0;
        third = 2 * RECORD;
    } else {
        second = 0;
        third = RECORD;
    }
    (void)StatusSkillGain(winner);
    wr8(rules_scratch_second, rd8(rules_scratch_second) >> 1);
    (void)StatusSkillGain(second);
    return StatusSkillGain(third);
}

/*
 * @routine C0:43B7 StatusSkillGain
 * WHAT IT DOES: Gives one character weapon skill points for the weapon in hand, and maybe a skill level.
 * HOW: Only for one who is in play and alive. The level may go as far as the weapon's own ($CFB0) allows;
 * there the points stay at 0. When the points reach the table's number the level's half byte goes up by
 * one, the points start at 0, the character's values are worked out anew, and a message and a sound tell
 * of it. At level 8 the points stay full.
 * WAITS: as the sound code does.
 * Entry: the character's record offset; the points at $03A6. Exit: Y as the last step leaves it.
 */
u16 StatusSkillGain(u16 who)
{
    struct r_a16_x16_y16 done;
    u8 points, weapon;
    u16 place, y;

    if (rd8(member_in_use + who) != IN_PLAY) {
        return who;
    }
    if (rd8(actor_condition_now + 1 + who) & 0x80) {
        return who;
    }
    wr8(rules_work_number, rd8(skill_points_needed + rd8(actor_weapon_skill + who)));
    weapon = rd8(actor_weapon_type + who);
    wr8(rules_count_or_limit, (u8)(rd8(weapon_levels + weapon) + 1));
    wr16(rules_product, who);
    wr16(rules_factor, who);
    if (rd8(actor_weapon_skill + who) == rd8(rules_count_or_limit)) {
        wr8(rules_sum, 0);
        return StatusSkillKeepPoints();
    }

    wr8(rules_factor, rd8(actor_weapon_type + who));
    place = rd16(rules_factor);
    points = rd8(actor_weapon_skill_points + place);
    points = (u8)(points + rd8(rules_scratch_second));
    wr8(rules_sum, points);
    if (points < rd8(rules_work_number)) {
        return StatusSkillKeepPoints();
    }
    if (rd8(actor_weapon_skill + who) == MOST_SKILL) {
        wr8(rules_sum, rd8(rules_work_number));
        return StatusSkillKeepPoints();
    }

    wr8(rules_sum, 0);
    weapon = rd8(actor_weapon_type + who);
    wr8(rules_work_number, weapon);
    wr8(rules_factor, weapon >> 1);
    place = rd16(rules_factor);
    if (weapon & 1) {
        wr8(actor_weapon_skills + place, (u8)(rd8(actor_weapon_skills + place) + 1));
    } else {
        wr8(actor_weapon_skills + place, (u8)(rd8(actor_weapon_skills + place) + 0x10));
    }
    y = StatusSkillKeepPoints();
    done = StatusActorUpdate(rd16(rules_product), y, RULES_PAGE);
    y = TextSayWeaponSkillUp(done.x);
    StatusPlaySound(SOUND_SKILL_UP);
    return y;
}

/*
 * @routine C0:444A StatusSkillKeepPoints
 * WHAT IT DOES: Puts a character's new skill points in his record.
 * HOW: One byte for each weapon, at the number of the one in hand.
 * WAITS: no.
 * Entry: the record's offset at $03CC, the points at $03D0. Exit: Y, the offset plus the weapon.
 */
u16 StatusSkillKeepPoints(void)
{
    u16 place = rd16(rules_product);

    wr8(rules_factor, rd8(actor_weapon_type + place));
    place = rd16(rules_factor);
    wr8(actor_weapon_skill_points + place, rd8(rules_sum));
    return place;
}

/* Whether the experience is enough for the next level: three bytes, the high one first. */
static bool enough_for_level(u16 who)
{
    u8 high = rd8(actor_next_level_at + 2 + who);
    u16 low;

    if (high != rd8(actor_experience + 2 + who)) {
        return high < rd8(actor_experience + 2 + who);
    }
    low = rd16(actor_next_level_at + who);
    return low <= rd16(actor_experience + who);
}

/*
 * @routine C0:445B StatusExperienceForAll
 * WHAT IT DOES: Gives each character the experience for a beaten enemy, and new levels.
 * HOW: The third character first. Only those in play with hit points left get it, each the whole of it. The
 * sum is capped at 9,999,999. As long as it reaches what the next level takes, and the level is below 99,
 * the level goes up: the values are worked out anew, a message and a sound tell of it, and all hit points
 * are given back.
 * WAITS: as the sound code does.
 * Entry: Y, handed through. Exit: Y as the last step leaves it.
 */
u16 StatusExperienceForAll(u16 y)
{
    struct r_a16_x16_y16 done;
    struct r_x16_y16 told;
    u16 who, enemy, sum;
    bool carry;

    wr8(rules_first + 1, 4);
    do {
        who = rd16(rules_first);
        if (rd8(member_in_use + who) == IN_PLAY) {
            y = rd16(object_hit_points + who);
            if (y != 0) {
                enemy = rd16(rules_second);
                y = enemy;
                carry = false;
                sum = rd16(actor_experience + enemy);
                sum = add16(sum, rd16(actor_experience + who), &carry);
                wr16(rules_sum, sum);
                wr8(rules_sum + 2, add8(0, rd8(actor_experience + 2 + who), &carry));
                StatusCapSum();
                wr16(actor_experience + who, rd16(rules_sum));
                wr8(actor_experience + 2 + who, rd8(rules_sum + 2));

                while (rd8(actor_level + who) != MOST_LEVEL && enough_for_level(who)) {
                    wr8(actor_level + who, (u8)(rd8(actor_level + who) + 1));
                    done = StatusActorUpdate(who, y, RULES_PAGE);
                    told = TextSayLevelUp(done.x);
                    who = told.x;
                    y = told.y;
                    StatusPlaySound(SOUND_LEVEL_UP);
                    wr16(object_hit_points + who, rd16(object_hit_points_most + who));
                    set8(rules_flags, PARTY_CHANGED);
                }
            }
        }
        (void)dec8(rules_first + 1);
    } while (!(dec8(rules_first + 1) & 0x80));
    return y;
}
