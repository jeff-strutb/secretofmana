/* The sums behind a blow: attack, defence, critical hits, and the long multiplications they need. */
#include "som.h"

enum {
    MOST = 99,
    MOST_WORD = 999,
    IS_HERO = 0x80,             /* $E1FB */
    ATTACK_UP = 0x40,           /* magic on an actor, $E1B0 */
    ATTACK_DOWN = 0x80,
    ASLEEP = 0x10,              /* $E190 */
    TINY = 0x02,                /* $E191 */
    HAS_WALL = 0x10,            /* $E1B1 */
    GIRL = 1
};

/* A random number up to a sixteenth of the one given. */
static u16 random_part(u16 number)
{
    return StatusRandomBelowFar(LO(number >> 4));
}

static u16 at_most_999(u16 number)
{
    return number < MOST_WORD ? number : MOST_WORD;
}

/*
 * @routine C0:51E7 StatusAttackRoll
 * WHAT IT DOES: Works out the strength of a blow before the defence is taken away.
 * HOW: The attack times 4 plus twice the charge, divided by 4; for the first character the Mana Sword's
 * strength is added to the charge first. Magic on the attacker makes that a quarter more or less. Magic on
 * the weapon (low half of $E1AE, 1 to 9) adds the first result divided by 10 less that number. Then comes the
 * factor of the elements, in halves. A tiny attacker does 1. If a number up to 100 is below the hit
 * percentage, the square of the extra force and up to a sixteenth of the sum are added; else only that
 * percentage of the strength counts. 999 at the most. The result is at $0389 and $0396.
 * WAITS: no.
 * Entry: the attacker's record offset; his number at $0382, hit percentage at $038D, factor at $038F. Exit:
 * nothing.
 */
void StatusAttackRoll(u16 attacker)
{
    u8 number, roll;
    u16 strength, magic;

    if (rd8(rules_first_number) == 0) {
        number = rd8(mana_sword_strength);
        if (number != 0) {
            number = (u8)(number + rd8(actor_charge + attacker));
            wr8(actor_charge + attacker, number);
        }
    }
    wr8(rules_factor, rd8(actor_attack + attacker));
    wr8(rules_factor + 1, 0);
    number = (u8)(rd8(actor_charge + attacker) << 1);
    wr8(blow_charge_twice, number);
    wr8(rules_sum, (u8)(number + 4));
    StatusMultiply();
    strength = rd16(rules_product) >> 2;
    wr16(blow_strength, strength);
    wr16(WRDIVL, strength);
    wr16(rules_share, strength >> 2);
    magic = rd16(actor_magic + attacker);
    if (magic & ATTACK_DOWN) {
        strength = rd16(blow_strength);
        strength = (u16)(strength - rd16(rules_share));
        wr16(blow_strength, strength);
    } else if (magic & ATTACK_UP) {
        strength = rd16(blow_strength);
        strength = (u16)(strength + rd16(rules_share));
        wr16(blow_strength, strength);
    }

    number = rd8(actor_weapon_magic + attacker) & 0x0F;
    if (number != 0) {
        wr8(rules_scratch, number);
        wr8(WRDIVB, (u8)(10 - rd8(rules_scratch)));
        strength = rd16(RDDIVL);
        strength = (u16)(strength + rd16(blow_strength));
        wr16(blow_strength, strength);
    }

    wr16(rules_scratch, rd16(blow_element_factor) & 0xFF);
    strength = 0;
    do {
        strength = (u16)(strength + rd16(blow_strength));
    } while (dec16(rules_scratch) != 0);
    wr16(blow_strength, at_most_999(strength >> 1));
    if (rd16(actor_condition_now + 1 + attacker) & TINY) {
        wr16(blow_strength, 1);
    }

    roll = StatusRandomBelowFar(101);
    if (roll < rd8(blow_hit_percent)) {
        number = rd8(actor_extra_force + attacker);
        wr8(WRMPYA, number);
        wr8(WRMPYB, number);
        strength = rd16(RDMPYL);
        strength = (u16)(strength + rd16(blow_strength));
        wr16(blow_strength, strength);
        strength = random_part(strength);
        strength = (u16)(strength + rd16(blow_strength));
    } else {
        wr8(rules_scratch_second, rd8(blow_hit_percent));
        wr16(rules_scratch_third, rd16(blow_strength));
        StatusPercentOf();
        strength = rd16(rules_scratch);
    }
    strength = at_most_999(strength);
    wr16(blow_strength, strength);
    wr16(blow_strength_kept, strength);
}

/*
 * @routine C0:52E7 StatusDefenceRoll
 * WHAT IT DOES: Works out how much defence there is against this blow.
 * HOW: If a number below 100 is below the evade percentage, the whole defence and up to a sixteenth more;
 * else only that percentage of it. For the second case the original works out a quarter more, then throws
 * that away by loading the percentage. 999 at the most.
 * WAITS: no.
 * Entry: the defence at $0394, the evade percentage at $038E. Exit: nothing; the result is at $0394.
 */
void StatusDefenceRoll(void)
{
    u8 roll = StatusRandomBelowFar(100);
    u16 defence;

    if (roll < rd8(blow_evade_percent)) {
        defence = random_part(rd16(blow_defence));
        defence = (u16)(defence + rd16(blow_defence));
    } else {
        wr16(rules_scratch_third, rd16(blow_defence));
        wr8(rules_scratch_second, rd8(blow_evade_percent));
        StatusPercentOf();
        defence = rd16(rules_scratch);
    }
    wr16(blow_defence, at_most_999(defence));
}

/* The strength of a blow while the weapon recharges; see the routine that follows. */
static void weaken_by_recharge(u16 attacker)
{
    u8 full, power, rest, low;
    u16 part;

    wr16(blow_strength, rd16(blow_strength) >> 1);
    wr16(rules_product, 0);
    wr16(rules_work_number, 0);
    wr8(rules_product + 2, 0);
    wr8(rules_work_number + 2, 0);
    wr8(rules_new_conditions, rd8(actor_agility + attacker));
    full = (u8)(MOST - rd8(rules_new_conditions));
    wr8(rules_new_conditions, (u8)((full >> 1) + 0x50));
    wr8(rules_scratch_third, rd8(actor_recharge + attacker));
    power = rd8(rules_new_conditions);
    power = (u8)(power - rd8(rules_scratch_third));

    /* strength times power: 24 bits at $03CC */
    wr8(WRMPYA, power);
    wr8(WRMPYB, rd8(blow_strength));
    wr16(rules_product, rd16(RDMPYL));
    wr8(WRMPYB, rd8(blow_strength + 1));
    part = rd16(RDMPYL);
    part = (u16)(part + rd16(rules_product + 1));
    wr16(rules_product + 1, part);

    /* divided by the full time: the upper 16 bits, then what is left of them with the lowest byte */
    wr16(WRDIVL, part);
    wr8(WRDIVB, rd8(rules_new_conditions));
    wr16(bits_to_tell_high, rd16(RDDIVL));
    rest = rd8(RDMPYL);
    low = rd8(rules_product);
    wr16(WRDIVL, W(rest, low));
    wr8(WRDIVB, rd8(rules_new_conditions));
    part = rd16(RDDIVL);
    part = (u16)(part + rd16(rules_work_number));
    wr16(blow_strength, part);
}

/*
 * @routine C0:532C StatusCriticalRoll
 * WHAT IT DOES: Rolls for a critical hit, which doubles the blow's strength, or weakens a blow made while the
 * weapon recharges.
 * HOW: The high half of $E1AE counts blows that are sure to be critical. Else the chance is that of the
 * attacker in 256, twice as much against one asleep, and for a character 5 more, 10 for the second one. A
 * critical hit is told in a message. While $E1ED counts there is no critical hit: the strength is half, and
 * of that as much as the weapon has recharged. The full time is $50 plus half of what the agility lacks to
 * 99.
 * WAITS: no.
 * Entry: the record offsets of the one struck and of the attacker; the strength at $0389. Exit: both offsets.
 */
struct r_x16_y16 StatusCriticalRoll(u16 struck, u16 attacker)
{
    struct r_x16_y16 at = { struck, attacker };
    u8 sure = rd8(actor_weapon_magic + attacker), chance, roll;

    if (sure & 0xF0) {
        wr8(actor_weapon_magic + attacker, (u8)(sure - 0x10));
    } else {
        if (rd8(actor_recharge + attacker) != 0) {
            weaken_by_recharge(attacker);
            return at;
        }
        wr8(rules_scratch, rd8(actor_critical + attacker));
        if (rd8(actor_condition_now + struck) & ASLEEP) {
            wr8(rules_scratch, (u8)(rd8(rules_scratch) << 1));
        }
        if (rd8(actor_marks + attacker) & IS_HERO) {
            u8 more = rd8(rules_first_number) == GIRL ? 10 : 5;

            chance = (u8)(rd8(rules_scratch) + more);
            wr8(rules_scratch, chance);
        }
        roll = StatusRandomByteFar();
        if (roll >= rd8(rules_scratch)) {
            return at;
        }
    }
    TextSayGetsWhacked(struck);
    at.x = rd16(rules_second);
    at.y = rd16(rules_first);
    wr16(blow_strength, (u16)(rd16(blow_strength) << 1));
    return at;
}

/*
 * @routine C0:541B StatusWallAgainstBlow
 * WHAT IT DOES: A wall around the one struck takes a fixed amount off the blow.
 * HOW: With bit 4 of $E1B1 the byte at $0390 is taken from the strength, and the defence does not count.
 * WAITS: no.
 * Entry: the record offset of the one struck; the strength at $0389. Exit: nothing.
 */
void StatusWallAgainstBlow(u16 struck)
{
    u16 strength;

    if (!(rd8(actor_shields + struck) & HAS_WALL)) {
        return;
    }
    wr16(rules_scratch, rd16(blow_wall) & 0xFF);
    strength = rd16(blow_strength);
    strength = (u16)(strength - rd16(rules_scratch));
    wr16(blow_strength, strength);
    wr16(blow_defence, 0);
}

/*
 * @routine C0:5437 StatusPercentOfFar
 * WHAT IT DOES: Takes a percentage of a number; the far way in.
 * HOW: A call.
 * WAITS: no.
 * Entry: the percentage at $03A6, the number at $03A8. Exit: nothing; the result is at $03A4.
 */
void StatusPercentOfFar(void)
{
    StatusPercentOf();
}

/*
 * @routine C0:543B StatusPercentOf
 * WHAT IT DOES: Takes a percentage of a number.
 * HOW: A byte times a word gives 24 bits at $03CC. The upper 16 are divided by 100, then what is left of them
 * together with the lowest byte; the two results are put together at $03D0.
 * WAITS: no.
 * Entry: the percentage at $03A6, the number (16 bits) at $03A8. Exit: nothing; the result is at $03A4.
 */
void StatusPercentOf(void)
{
    u8 rest, low;
    u16 part;

    wr8(rules_product + 2, 0);
    wr8(WRMPYA, rd8(rules_scratch_second));
    wr8(WRMPYB, rd8(rules_scratch_third));
    wr16(rules_product, rd16(RDMPYL));
    wr8(WRMPYB, rd8(rules_scratch_third + 1));
    part = rd16(RDMPYL);
    part = (u16)(part + rd16(rules_product + 1));
    wr16(rules_product + 1, part);
    wr16(WRDIVL, part);
    wr8(WRDIVB, 100);
    wr8(rules_sum, 0);
    wr16(rules_sum + 1, rd16(RDDIVL));
    rest = rd8(RDMPYL);
    low = rd8(rules_product);
    wr16(WRDIVL, W(rest, low));
    wr8(WRDIVB, 100);
    part = rd16(RDDIVL);
    part = (u16)(part + rd16(rules_sum));
    wr16(rules_scratch, part);
}

/*
 * @routine C0:54B2 StatusMultiplyFar
 * WHAT IT DOES: Multiplies a byte by a word; the far way in.
 * HOW: A call.
 * WAITS: no.
 * Entry: the byte at $03D0, the word at $03D4. Exit: nothing; the result is at $03CC.
 */
void StatusMultiplyFar(void)
{
    StatusMultiply();
}

/*
 * @routine C0:54B6 StatusMultiply
 * WHAT IT DOES: Multiplies a byte by a word.
 * HOW: Two multiplications by the hardware, the second added one byte up.
 * WAITS: no.
 * Entry: the byte at $03D0, the word at $03D4. Exit: nothing; the result, 24 bits, is at $03CC.
 */
void StatusMultiply(void)
{
    u16 part;

    wr8(WRMPYA, rd8(rules_sum));
    wr8(WRMPYB, rd8(rules_factor));
    wr16(rules_product + 1, 0);
    wr16(rules_product, rd16(RDMPYL));
    wr8(WRMPYB, rd8(rules_factor + 1));
    part = rd16(RDMPYL);
    part = (u16)(part + rd16(rules_product + 1));
    wr16(rules_product + 1, part);
}
