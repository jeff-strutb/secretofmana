/* A blow with a weapon: whether it hits, and what it does to the one struck and the one who struck. */
#include "som.h"

enum {
    RULES_PAGE = 0x0300,        /* the rules' direct page */
    MOST = 99,
    MOST_WORD = 999,
    FIRST_OF_OTHERS = 3,        /* the actors after the three characters */
    IS_HERO = 0x80,             /* $E1FB */
    LOOK_CHANGED = 0x04,        /* $E1FA */
    SHOW_DAMAGE = 0xD0,         /* $E175 */
    DEFENCE_UP = 0x01,          /* magic on an actor, $E1B0 */
    DEFENCE_DOWN = 0x02,
    EVADE_UP = 0x04,
    EVADE_DOWN = 0x08,
    HIT_UP = 0x10,
    HIT_DOWN = 0x20,
    IN_BARREL = 0x04,           /* $E191 */
    TINY = 0x02,
    HIT_WORSE = 0x04,           /* $E190 */
    ASLEEP = 0x10,
    DRAINS = 0x0040,            /* the word at $E195 */
    UNDEAD = 0x0020             /* the word at $E192 */
};

/* One bit of $0392 was set: the blow of the actor it stands for. */
static struct r_x16_y16 take_blow(struct r_x16_y16 at)
{
    u8 number;

    wr8(rules_scratch, 2 * FIRST_OF_OTHERS - 1);
    if (!(rd8(actor_marks + at.x) & IS_HERO)) {
        wr8(rules_scratch, FIRST_OF_OTHERS - 1);
    }
    number = rd8(rules_scratch);
    number = (u8)(number - rd8(blow_attacker_count));
    wr8(rules_first_number, number);
    wr8(rules_first + 1, (u8)(number << 1));
    at.y = rd16(rules_first);
    if (rd16(object_hit_points + at.y) == 0) {
        return at;
    }
    if (!StatusBlowHits(at.y)) {
        StatusActDodgeFar(at.x);
        return at;
    }
    wr8(actor_attacker + at.x, rd8(rules_first_number));
    StatusBlowElements(at.x, at.y);
    at = StatusBlowDamage(at.x, at.y);
    StatusBlowAilments(at.x, at.y);
    return at;
}

/*
 * @routine C0:4F7B StatusBlowsTaken
 * WHAT IT DOES: Works out all blows an actor has been dealt since the last turn.
 * HOW: The sprite code leaves a bit in $E059 for each of three actors that touched this one with a weapon:
 * the characters for an enemy, actors 3 to 5 for a character. An actor in a barrel or without hit points
 * takes none. For each attacker who still has hit points it is rolled whether he hits; then the damage and
 * the ailments are worked out, or the actor dodges. At the end new ailments are put into force.
 * WAITS: no.
 * Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y as the last step leaves
 * it.
 */
struct r_x16_y16 StatusBlowsTaken(u16 who, u16 y)
{
    struct r_x16_y16 at = { who, y };
    struct r_a16_x16_y16 done;
    u8 bits;

    if (rd8(actor_condition_now + 1 + who) & IN_BARREL) {
        wr8(menu_actor_hit_by + who, 0);
        return at;
    }
    at.y = rd16(object_hit_points + who);
    if (at.y == 0) {
        wr8(menu_actor_hit_by + who, 0);
        return at;
    }
    bits = rd8(menu_actor_hit_by + who);
    if (bits == 0) {
        wr8(menu_actor_hit_by + who, 0);
        return at;
    }
    wr8(blow_attackers, bits);
    wr8(menu_actor_hit_by + who, 0);
    StatusStruckValues(who);
    wr8(blow_attacker_count, 2);
    wr8(rules_first, 0);
    do {
        bits = rd8(blow_attackers);
        wr8(blow_attackers, bits >> 1);
        if (bits & 1) {
            at = take_blow(at);
        }
    } while (!(dec8(blow_attacker_count) & 0x80));
    done = StatusAilmentsEnforce(at.x, at.y);
    return (struct r_x16_y16){ done.x, done.y };
}

/*
 * @routine C0:4FED StatusStruckValues
 * WHAT IT DOES: Works out evade and defence of the actor that is struck, with the magic that is on it.
 * HOW: Magic makes each a quarter more or a quarter less. A tiny actor has a quarter of the defence. The
 * evade is held at 99 at $038E, the defence at 999 at $0387.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusStruckValues(u16 who)
{
    u8 evade = rd8(actor_evade_percent + who), magic;
    u16 defence, bits;

    wr8(blow_evade_percent, evade);
    wr8(rules_scratch_second, evade >> 2);
    magic = rd8(actor_magic + who);
    if (magic & EVADE_UP) {
        evade = rd8(blow_evade_percent);
        evade = (u8)(evade + rd8(rules_scratch_second));
        wr8(blow_evade_percent, evade);
    } else if (magic & EVADE_DOWN) {
        evade = rd8(blow_evade_percent);
        evade = (u8)(evade - rd8(rules_scratch_second));
        wr8(blow_evade_percent, evade);
    }
    if (rd8(blow_evade_percent) > MOST) {
        wr8(blow_evade_percent, MOST);
    }

    defence = rd16(actor_defence + who);
    wr16(blow_defence_full, defence);
    wr16(rules_share, defence >> 2);
    bits = rd16(actor_magic + who);
    if (bits & DEFENCE_UP) {
        defence = rd16(blow_defence_full);
        defence = (u16)(defence + rd16(rules_share));
        wr16(blow_defence_full, defence);
    } else if (bits & DEFENCE_DOWN) {
        defence = rd16(blow_defence_full);
        defence = (u16)(defence - rd16(rules_share));
        wr16(blow_defence_full, defence);
    }
    if (rd16(actor_condition_now + 1 + who) & TINY) {
        wr16(blow_defence_full, rd16(blow_defence_full) >> 2);
    }
    if (rd16(blow_defence_full) > MOST_WORD) {
        wr16(blow_defence_full, MOST_WORD);
    }
}

/*
 * @routine C0:505B StatusBlowHits
 * WHAT IT DOES: Rolls whether a blow hits.
 * HOW: The attacker's hit percentage, a sixteenth less with ailment bit 2, a quarter more or less by magic,
 * 99 at the most, and half of it while the weapon recharges. It must reach half the evade at $038E plus a
 * random part of that half. A bug: without that ailment the quarter is taken from the byte with the ailments
 * instead of the percentage, so that the magic does next to nothing.
 * WAITS: no.
 * Entry: the attacker's record offset. Exit: whether it hits.
 */
bool StatusBlowHits(u16 attacker)
{
    u8 base, hit, half, needed;

    wr8(blow_hit_percent, rd8(actor_hit_percent + attacker));
    base = rd8(actor_condition_now + attacker);
    if (base & HIT_WORSE) {
        wr8(rules_scratch, rd8(blow_hit_percent) >> 4);
        base = rd8(blow_hit_percent);
        base = (u8)(base - rd8(rules_scratch));
        wr8(blow_hit_percent, base);
    }
    wr8(rules_scratch_second, base >> 2);
    base = rd8(actor_magic + attacker);
    if (base & HIT_UP) {
        hit = rd8(blow_hit_percent);
        hit = (u8)(hit + rd8(rules_scratch_second));
        wr8(blow_hit_percent, hit);
    } else if (base & HIT_DOWN) {
        hit = rd8(blow_hit_percent);
        hit = (u8)(hit - rd8(rules_scratch_second));
        wr8(blow_hit_percent, hit);
    }
    if (rd8(blow_hit_percent) > MOST) {
        wr8(blow_hit_percent, MOST);
    }
    if (rd8(actor_recharge + attacker) != 0) {
        wr8(blow_hit_percent, rd8(blow_hit_percent) >> 1);
    }

    wr8(WRMPYA, StatusRandomByteFar());
    half = rd8(blow_evade_percent) >> 1;
    wr8(WRMPYB, half);
    wr8(rules_scratch, half);
    needed = rd8(RDMPYH);
    needed = (u8)(needed + rd8(rules_scratch));
    wr8(rules_scratch, needed);
    hit = rd8(blow_hit_percent);
    return hit >= rd8(rules_scratch);
}

/*
 * @routine C0:50CA StatusBlowElements
 * WHAT IT DOES: Finds how the elements change a blow, and counts the magic on the attacker's weapon.
 * HOW: $038F is the damage's factor in halves: 1 if the elements are resisted, 4 if they hurt more, else 2.
 * The elements of the blow are read from the record of the one struck, not the attacker's: his own weapon
 * decides. $E19D counts the blows for which the attacker's weapon keeps its magic. After the last one the low
 * bits of that magic go, his values are worked out anew, and a message says that it has faded.
 * WAITS: no.
 * Entry: the record offsets of the one struck and of the attacker. Exit: nothing.
 */
void StatusBlowElements(u16 struck, u16 attacker)
{
    struct r_a16_x16_y16 done;
    u16 elements = rd16(actor_weapon_against + struck);
    u8 left;

    if (elements & rd16(actor_resisted_elements + struck)) {
        wr8(blow_element_factor, 1);
    } else if (elements & rd16(actor_weak_elements + struck)) {
        wr8(blow_element_factor, 4);
    } else {
        wr8(blow_element_factor, 2);
    }

    left = rd8(actor_weapon_magic_left + attacker);
    if (left == 0) {
        return;
    }
    left--;
    wr8(actor_weapon_magic_left + attacker, left);
    if (left != 0) {
        return;
    }
    wr8(actor_weapon_magic + attacker, rd8(actor_weapon_magic + attacker) & 0xF0);
    done = StatusActorUpdate(attacker, attacker, RULES_PAGE);
    (void)TextSayMagicFaded(done.x);
    set8(actor_changes + attacker, LOOK_CHANGED);
}

/*
 * @routine C0:5119 StatusBlowAilments
 * WHAT IT DOES: Wakes the one struck and rolls whether the weapon's ailments take hold.
 * HOW: Ailment bit 4 ends with any blow. If none of the weapon's ailments is one the actor is guarded
 * against, a number below 100 must be under the weapon's chance, and there must be damage. Then the ailments
 * go to $039A, from where a later routine puts them into force.
 * WAITS: no.
 * Entry: the record offsets of the one struck and of the attacker. Exit: nothing.
 */
void StatusBlowAilments(u16 struck, u16 attacker)
{
    u8 conditions = rd8(actor_condition_now + struck), roll;
    u16 ailments;

    if (conditions & ASLEEP) {
        wr8(actor_condition_now + struck, (u8)(conditions & ~ASLEEP));
    }
    ailments = rd16(actor_weapon_ailments + attacker);
    if (ailments & rd16(actor_guarded_ailments + struck)) {
        return;
    }
    roll = StatusRandomBelowFar(100);
    if (roll >= rd8(actor_ailment_chance + attacker)) {
        return;
    }
    if (rd16(actor_damage + struck) != 0) {
        wr16(blow_ailments, rd16(actor_weapon_ailments + attacker));
    }
}

/* Adds the damage at $0389 to a word of a record. */
static void add_damage_to(u32 place)
{
    u16 sum = rd16(blow_strength);

    sum = (u16)(sum + rd16(place));
    wr16(place, sum);
}

/*
 * @routine C0:514B StatusBlowDamage
 * WHAT IT DOES: Works out the damage of a blow that hit, and who gets it.
 * HOW: Attack less defence, after critical hits and the wall. If nothing is left the one struck dodges, and
 * an enemy shows the number 0 if nothing else is waiting there. A weapon that drains also heals the attacker
 * by as much; against the undead it works the other way round: the attacker is hurt, and by himself, and the
 * undead healed.
 * WAITS: no.
 * Entry: the record offsets of the one struck and of the attacker. Exit: both, as the critical hit leaves
 * them.
 */
struct r_x16_y16 StatusBlowDamage(u16 struck, u16 attacker)
{
    struct r_x16_y16 at;
    u16 damage;

    wr8(blow_wall, rd8(actor_wall_strength + struck));
    wr8(actor_killer + struck, rd8(rules_first_number));
    wr16(blow_defence, rd16(blow_defence_full));
    StatusAttackRoll(attacker);
    StatusDefenceRoll();
    at = StatusCriticalRoll(struck, attacker);
    StatusWallAgainstBlow(at.x);
    damage = rd16(blow_strength);
    damage = (u16)(damage - rd16(blow_defence));
    if (damage == 0 || (damage & 0x8000)) {
        StatusActDodgeFar(at.x);
        if (rd8(actor_marks + at.x) & IS_HERO) {
            return at;
        }
        if (rd16(actor_damage + at.x) == 0 && rd8(actor_show_number + at.x) == 0) {
            wr8(actor_number + at.x, 0);
            wr8(actor_number + 1 + at.x, 0);
            wr8(actor_show_number + at.x, SHOW_DAMAGE);
        }
        return at;
    }

    wr16(blow_strength, damage);
    if (!(rd16(actor_weapon_elements + at.y) & DRAINS)) {
        add_damage_to(actor_damage + at.x);
    } else if (!(rd16(actor_family + at.x) & UNDEAD)) {
        add_damage_to(actor_damage + at.x);
        add_damage_to(actor_healing + at.y);
    } else {
        add_damage_to(actor_damage + at.y);
        add_damage_to(actor_healing + at.x);
        wr8(actor_killer + at.y, rd8(rules_first_number));
    }
    return at;
}
