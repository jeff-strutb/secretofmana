/* strike_damage.c: the sums behind a blow: attack, defence, critical hits, the wall. */
#include "menu/strike_damage.h"

#include "menu/battle_messages.h"
#include "menu/status_random.h"
#include "plus/blows.h"
#include "plus/plus.h"
#include "plus/spells.h"

enum {
    MOST_STRENGTH = 999,
    FULL_RECHARGE = 0x50        /* the time a weapon takes, with half of what the agility lacks to 99 on top */
};

/* A random number up to a sixteenth of the one given. */
static u16 random_part(u16 number)
{
    return StatusRandomBelow((u8)(number / 16));        /* a sum above 4095 counts by its low 12 bits here */
}

static u16 at_most_999(u16 number)
{
    return number < MOST_STRENGTH ? number : MOST_STRENGTH;
}

/* Attack and charge, with the magic on the attacker, on his weapon and on him who is struck. */
static u16 strength_before_luck(const Blow *blow)
{
    const Actor *attacker = blow->attacker;
    u16 plain = (u16)((u8)(attacker->charge * 2 + 4) * attacker->attack / 4);
    u16 strength = plain;

    if (plus(PLUS_BONUS_WEAPON_DAMAGE))
        return attacker->condition & AILMENT_TINY ? 1 : at_most_999((u16)plus_blow_strength(blow, plain));

    if (attacker->magic & MAGIC_ATTACK_DOWN) {
        strength -= plain / 4;
    } else if (attacker->magic & MAGIC_ATTACK_UP) {
        strength += plain / 4;
    }
    if (attacker->weapon_magic != 0) {
        strength += plain / (10 - attacker->weapon_magic);
    }
    if (attacker->condition & AILMENT_TINY) {
        return 1;
    }
    return at_most_999((u16)(strength * blow->element_factor) / 2);
}

/*
 * @routine C0:51E7 StatusAttackRoll
 * WHAT IT DOES: Works out the strength of a blow before the defence is taken away.
 * HOW: The attack times 4 plus twice the charge, divided by 4; the Mana Sword's strength goes into the first hero's charge
 * and stays there. Magic on the attacker makes it a quarter more or less, magic on the weapon adds the first result divided
 * by 10 less its strength. Then comes the factor of the elements. With luck by the hit percentage the square of the extra
 * force and up to a sixteenth of the sum are added; else only that percentage of the strength counts.
 */
void StatusAttackRoll(Blow *blow)
{
    Actor *attacker = blow->attacker;

    if (attacker == &g.actors[0]) {
        attacker->charge += g.mana_sword_strength;
    }
    g.magic_level = (u8)(attacker->charge * 2);         /* by which a balloon looks that comes from this blow */

    u16 strength = strength_before_luck(blow);
    if (StatusRandomBelow(101) < blow->hit_percent) {
        strength += (u16)(attacker->extra_force * attacker->extra_force);
        strength += random_part(strength);
    } else {
        strength = StatusPercentOf(strength, blow->hit_percent);
    }
    blow->strength = at_most_999(strength);
    g.rules_strength = blow->strength;
}

/*
 * @routine C0:52E7 StatusDefenceRoll
 * WHAT IT DOES: Works out how much defence there is against this blow: with luck by the evade percentage all of it and up
 * to a sixteenth more, else only that percentage of it.
 */
void StatusDefenceRoll(Blow *blow)
{
    u16 defence = blow->defence;

    if (StatusRandomBelow(100) < blow->evade_percent) {
        defence += random_part(defence);
    } else {
        defence = StatusPercentOf(defence, blow->evade_percent);
    }
    blow->defence = at_most_999(defence);
}

/* The strength of a blow while the weapon recharges: half ("New Game +": all), and of that as much as it has recharged. */
static u16 weakened_by_recharge(u16 strength, const Actor *attacker)
{
    u8 full = (u8)(FULL_RECHARGE + (99 - attacker->agility) / 2);
    /* where more time is left than that, as after a change of agility, this wraps and the blow is strong */
    u8 done = (u8)(full - attacker->recharge);

    return (u16)((u32)(plus(PLUS_FULL_PERCENTAGE_DAMAGE) ? strength : strength / 2) * done / full);
}

/*
 * @routine C0:532C StatusCriticalRoll
 * WHAT IT DOES: Rolls for a critical hit, which doubles the blow's strength and is told in a message, or weakens a blow made
 * while the weapon recharges.
 * HOW: The moon's energy gives a number of blows that are sure to be critical, recharging or not. Else the chance is that
 * of the attacker in 256, twice as much against one asleep, and for a hero 5 more, for the girl 10.
 */
void StatusCriticalRoll(Blow *blow)
{
    Actor *attacker = blow->attacker;

    if (attacker->sure_criticals != 0) {
        attacker->sure_criticals--;
    } else if (attacker->recharge != 0) {
        blow->strength = weakened_by_recharge(blow->strength, attacker);
        return;
    } else {
        int chance = attacker->critical;

        if (blow->struck->condition & AILMENT_ASLEEP) {
            chance *= 2;
        }
        if (attacker->marks & MARK_HERO) {
            chance += actor_number(attacker) == GIRL ? 10 : 5;
        }
        if (StatusRandom() >= chance) {
            return;
        }
    }
    TextSayGetsWhacked(blow->struck);
    blow->strength *= 2;
}

/*
 * @routine C0:541B StatusWallAgainstBlow
 * WHAT IT DOES: A wall around the one struck takes a fixed amount off the blow, in place of the defence.
 */
void StatusWallAgainstBlow(Blow *blow)
{
    if ((blow->struck->shields & SHIELD_BARRIER) && !plus_fire_barrier(blow->struck)) {
        blow->strength = blow->strength > blow->wall ? blow->strength - blow->wall : 0;
        blow->defence = 0;
    }
}
