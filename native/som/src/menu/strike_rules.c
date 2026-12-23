/* strike_rules.c: a blow with a weapon: whether it hits, and what it does to the one struck and the one who struck. */
#include "menu/strike_rules.h"

#include "engine/ailments.h"
#include "engine/objects.h"
#include "menu/actor_acts.h"
#include "menu/actor_turn.h"
#include "menu/actor_values.h"
#include "menu/battle_messages.h"
#include "menu/status_random.h"
#include "menu/strike_damage.h"
#include "plus/blocking.h"
#include "plus/feedback.h"
#include "plus/plus.h"
#include "plus/spells.h"

enum {
    MOST_PERCENT = 99,
    MOST_DEFENCE = 999,
    ATTACKERS = 3,              /* that a.hit_by has bits for */
    WEAPON_DRAINS = 0x40,       /* Actor.weapon_elements */
    FAMILY_UNDEAD = 0x20,       /* Actor.family */
    FAMILY_GHOSTLY = 0x60       /* and those who turn the taking of magic points round */
};

/*
 * @routine C0:4FED StatusStruckValues
 * WHAT IT DOES: Works out evade and defence of the one struck: magic makes each a quarter more or less, and one who is
 * tiny has a quarter of the defence, in a "New Game +" three. One who is petrified has a quarter more there.
 */
static void StatusStruckValues(Blow *blow)
{
    const Actor *who = blow->struck;
    int evade = who->evade_percent;                     /* 99 at the most, as it comes from StatusLimitDefence */
    int defence = who->defence;                         /* 999 */

    if (who->magic & MAGIC_EVADE_UP) {
        evade += evade / 4;
    } else if (who->magic & MAGIC_EVADE_DOWN) {
        evade -= evade / 4;
    }
    if (who->magic & MAGIC_DEFENCE_UP) {
        defence += defence / 4;
    } else if (who->magic & MAGIC_DEFENCE_DOWN) {
        defence -= defence / 4;
    }
    if (who->condition & AILMENT_TINY) {
        defence = plus(PLUS_LESS_FRAGILE_PYGMY) ? defence - defence / 4 : defence / 4;
    }
    if ((who->condition & AILMENT_PETRIFIED) && plus(PLUS_DEFENSIVE_PETRIFY)) {
        defence += defence / 4;
    }
    blow->evade_percent = (u8)(evade > MOST_PERCENT ? MOST_PERCENT : evade);
    blow->defence = (u16)(defence > MOST_DEFENCE ? MOST_DEFENCE : defence);
}

/*
 * @routine C0:505B StatusBlowHits
 * WHAT IT DOES: Rolls whether a blow hits.
 * HOW: The attacker's hit percentage, a sixteenth less when he is tangled up, a quarter more or less by magic, and half of
 * it while his weapon recharges. It must reach half the evade plus a random part of that half. In the original, unless he is
 * tangled up, the quarter is not one of the percentage but one of the number his lesser ailments make, so that the magic does
 * nothing for one who has none. That mistake is not made here.
 */
static bool StatusBlowHits(Blow *blow)
{
    const Actor *attacker = blow->attacker;
    u8 hit = attacker->hit_percent;

    if (attacker->condition & AILMENT_TANGLED) {
        hit -= hit / 16;
    }
    u8 quarter = hit / 4;
    if (attacker->magic & MAGIC_HIT_UP) {
        hit += quarter;
    } else if (attacker->magic & MAGIC_HIT_DOWN) {
        hit -= quarter;
    }
    if (hit > MOST_PERCENT) {
        hit = MOST_PERCENT;
    }
    if (attacker->recharge != 0) {
        hit /= 2;
    }
    blow->hit_percent = hit;

    int half = blow->evade_percent / 2;
    return hit >= half + StatusRandom() * half / 256;
}

/*
 * @routine C0:50CA StatusBlowElements
 * WHAT IT DOES: Finds how the elements change a blow, and counts the blows for which the magic on the attacker's weapon
 * lasts (weapon_magic_wears).
 * HOW: A mistake of the original: the elements of the blow are read from the one struck, not from the attacker, so it is
 * his own weapon that decides. A "New Game +" has other rules (plus/blows.h).
 */
static void StatusBlowElements(Blow *blow)
{
    const Actor *struck = blow->struck;

    if (struck->weapon_elements & struck->resisted_elements) {
        blow->element_factor = 1;
    } else if (struck->weapon_elements & struck->weak_elements) {
        blow->element_factor = 4;
    } else {
        blow->element_factor = 2;
    }
}

/* Counts the blows for which the magic on the weapon lasts. After the last one it goes, and a message says so. The original does this
   before the blow is worked out, so that the last one has nothing of it any more. */
static void weapon_magic_wears(Actor *attacker)
{
    if (attacker->weapon_magic_left == 0) {
        return;
    }
    attacker->weapon_magic_left--;
    if (attacker->weapon_magic_left == 0) {
        attacker->weapon_magic = 0;
        StatusActorUpdate(attacker);
        TextSayMagicFaded(attacker);
        attacker->changes |= CHANGED_LOOK;
    }
}

/*
 * @routine C0:5119 StatusBlowAilments
 * WHAT IT DOES: Wakes the one struck and rolls whether the weapon's ailments take hold.
 * HOW: Not when he is guarded against one of them, nor without damage. They are put into force after all blows. In a "New Game +" this
 * blow must be the one that harms him, and magic on the weapon makes the chance twice as great.
 */
static void StatusBlowAilments(const Blow *blow)
{
    Actor *struck = blow->struck;
    const Actor *attacker = blow->attacker;

    struck->condition &= (u16)~AILMENT_ASLEEP;
    if (attacker->weapon_ailments & struck->guarded_ailments) {
        return;
    }
    if (plus(PLUS_DOUBLE_SABER_STATUS_CHANCE)) {
        if (blow->harms && StatusRandomBelow(attacker->weapon_magic_left != 0 ? 50 : 100) < attacker->ailment_chance)
            g.rules_ailments_given = attacker->weapon_ailments;
        return;
    }
    if (StatusRandomBelow(100) < attacker->ailment_chance && struck->damage != 0) {
        g.rules_ailments_given = attacker->weapon_ailments;
    }
}

/* Gives hit points at once, without a number that tells of them. */
static void heal_quietly(Actor *who, int points)
{
    int sum = who->hit_points + points;

    who->hit_points = sum < who->hit_points_most ? (u16)sum : who->hit_points_most;
    g.party_changed = true;
}

/*
 * @routine C0:514B StatusBlowDamage
 * WHAT IT DOES: Works out the damage of a blow that hit, and who gets it.
 * HOW: Attack less defence, after critical hits and the wall. If nothing is left the one struck dodges, and an enemy shows
 * the number 0 if no other waits there. A weapon that drains also heals the attacker by as much. Against the undead that
 * works the other way round: they are healed, and the attacker is hurt, as if by himself.
 */
static void StatusBlowDamage(Blow *blow)
{
    Actor *struck = blow->struck;
    Actor *attacker = blow->attacker;

    blow->wall = struck->wall_strength;
    struck->killer = (u8)actor_number(attacker);
    StatusAttackRoll(blow);
    StatusDefenceRoll(blow);
    StatusCriticalRoll(blow);
    StatusWallAgainstBlow(blow);

    int damage = blow->strength - blow->defence;
    if (damage <= 0 && plus(PLUS_NO_AUTOMATIC_BLOCKING) && (struck->marks & MARK_HERO) && (struck->player != 0 || struck->player_waits != 0)
        && struck->deed != DEED_POSE)
        damage = struck->blocks ? 0 : 1;
    if (damage <= 0) {
        StatusActDodge(struck);
        if (!(struck->marks & MARK_HERO) && struck->damage == 0 && struck->show_number == SHOW_NOTHING) {
            struck->number = 0;
            struck->show_number = SHOW_DAMAGE;
        }
        return;
    }
    blow->harms = true;
    if (plus(PLUS_SHADOW_SABER_REPLACES_EVIL_GATE))
        plus_blow_takes_magic(struck, attacker);
    if (!(attacker->weapon_elements & WEAPON_DRAINS)) {
        struck->damage += (u16)damage;
    } else if (!(struck->family & (plus(PLUS_MOON_SABER_REVERSIBLE) ? FAMILY_GHOSTLY : FAMILY_UNDEAD))) {
        struck->damage += (u16)damage;
        if (plus(PLUS_REDUCE_MOON_SABER_HEALING))
            heal_quietly(attacker, damage / 2);
        else
            attacker->healing += (u16)damage;
    } else {
        attacker->damage += (u16)damage;
        struck->healing += (u16)damage;
        attacker->killer = (u8)actor_number(attacker);
        return;
    }
    plus_blow_felt(struck, attacker);
}

static void take_blow(Actor *struck, Actor *attacker, const Blow *values)
{
    Blow blow = *values;

    blow.attacker = attacker;
    if (attacker->hit_points == 0) {
        return;
    }
    if (!StatusBlowHits(&blow)) {
        StatusActDodge(struck);
        return;
    }
    struck->attacker = (u8)actor_number(attacker);
    StatusBlowElements(&blow);
    StatusBlowDamage(&blow);
    StatusBlowAilments(&blow);
    weapon_magic_wears(attacker);
}

/*
 * @routine C0:4F7B StatusBlowsTaken
 * WHAT IT DOES: Works out all blows an actor has been dealt since its last turn.
 * HOW: hit_by has a bit for each of the three on the other side: the heroes for an enemy, actors 3 to 5 for a hero. One in
 * a barrel or without hit points takes no blow.
 */
void StatusBlowsTaken(Actor *struck)
{
    u8 hit_by = struck->hit_by;

    struck->hit_by = 0;
    if ((struck->condition & AILMENT_BARREL) || struck->hit_points == 0 || hit_by == 0) {
        return;
    }
    Actor *others = (struck->marks & MARK_HERO) ? &g.actors[HEROES] : &g.actors[0];
    Blow values = { .struck = struck };

    StatusStruckValues(&values);
    for (int i = 0; i < ATTACKERS; i++) {
        if (hit_by & (1 << i)) {
            if (plus(PLUS_MANUAL_BLOCK) && others[i].hit_points != 0 && plus_blocks_blow(struck, &others[i]))
                values.defence = MOST_DEFENCE;          /* he is on his guard against the next one too */
            else
                take_blow(struck, &others[i], &values);
        }
    }
    StatusAilmentsEnforce(struck);
}
