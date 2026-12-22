/* The movements an actor makes when it is struck, dodges, falls or is healed. */
#include "som.h"

enum {
    CANNOT_MOVE = 0xC578,       /* ailments of the word at $E190 that keep an actor as it is */
    HERO_OR_SPECIAL = 0x81,     /* $E1FB */
    IS_HERO = 0x80,
    DOWN_BITS = 0x03,           /* $E190 */
    NO_ACT = 0x80,              /* $E1E5 */
    ACT_ENEMY_STRUCK = 0x08,
    ACT_ENEMY_DODGES = 0x0C,
    ACT_HERO_STRUCK = 0x0D,
    ACT_HERO_DODGES = 0x11,
    ACT_ENEMY_HEALED = 0x12,
    ACT_HERO_HEALED = 0x2B,
    SHORTEST_FALL = 6
};

/*
 * @routine C0:4E6B StatusActDodgeFar
 * WHAT IT DOES: Has an actor dodge a blow; the far way in.
 * HOW: A call.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusActDodgeFar(u16 who)
{
    StatusActDodge(who);
}

/*
 * @routine C0:4E6F StatusActDodge
 * WHAT IT DOES: Has an actor dodge a blow that missed.
 * HOW: One of three acts by chance, $11 to $13 for a character or one of the special enemies, $0C to $0E for
 * the others. Not for one who is down or held by an ailment, who has another act waiting, or whose number is
 * still to be shown.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusActDodge(u16 who)
{
    u8 act;

    if (rd16(actor_condition_now + who) & 0xC57D) {
        return;
    }
    if (!(rd8(actor_act + who) & NO_ACT)) {
        return;
    }
    if (rd8(actor_show_number + who) != 0) {
        return;
    }
    wr8(WRMPYA, LO(StatusRandom()));
    wr8(WRMPYB, 3);
    act = (rd8(actor_marks + who) & HERO_OR_SPECIAL) ? ACT_HERO_DODGES : ACT_ENEMY_DODGES;
    act = (u8)(act + rd8(RDMPYH));
    wr8(actor_act + who, act);
}

/*
 * @routine C0:4EA9 StatusActFallDead
 * WHAT IT DOES: Has an actor without hit points fall.
 * HOW: The act after the one for being struck, whose number is at $03A4; it stays down for $20 turns.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusActFallDead(u16 who)
{
    wr8(actor_act + who, (u8)(rd8(rules_scratch) + 1));
    wr8(actor_condition_now + who, 0x02);
    wr8(actor_ailment_timers + 2 + who, 0x20);
}

/*
 * @routine C0:4EBC StatusActStruck
 * WHAT IT DOES: Has an actor flinch or fall from the damage it has taken.
 * HOW: Damage above a quarter of its most hit points makes it fall (the next act, and bit 1 of $E190), less
 * makes it flinch (bit 0). An enemy stays so for an eighth of the damage in turns, at least 6, a character
 * for 1. Without hit points it falls dead. An actor held by an ailment does nothing.
 * WAITS: no.
 * Entry: the actor record's offset; the damage at $0389. Exit: A, of which only the high byte counts: that of
 * the ailments, of an eighth of the damage, or 0.
 */
u16 StatusActStruck(u16 who)
{
    u16 conditions = rd16(actor_condition_now + who);
    u16 quarter, eighth;
    u8 turns, bits;

    if (conditions & CANNOT_MOVE) {
        return conditions;
    }
    wr8(rules_new_conditions, 1);
    wr8(rules_scratch, ACT_HERO_STRUCK);
    if (!(rd8(actor_marks + who) & HERO_OR_SPECIAL)) {
        wr8(rules_scratch, ACT_ENEMY_STRUCK);
    }
    if (rd16(object_hit_points + who) == 0) {
        StatusActFallDead(who);
        return 0x20;
    }
    quarter = rd16(object_hit_points_most + who) >> 2;
    wr16(rules_scratch_third, quarter);
    if (quarter < rd16(blow_strength)) {
        (void)inc16(rules_scratch);
        wr16(rules_new_conditions, (u16)(rd16(rules_new_conditions) << 1));
    }
    eighth = rd16(blow_strength) >> 3;
    turns = LO(eighth) >= SHORTEST_FALL ? LO(eighth) : SHORTEST_FALL;
    wr8(rules_scratch_fourth, turns);
    StatusActSet(rd8(rules_scratch), who);
    bits = (u8)(rd8(actor_condition_now + who) & ~DOWN_BITS);
    bits |= rd8(rules_new_conditions);
    wr8(actor_condition_now + who, bits);
    turns = (rd8(actor_marks + who) & IS_HERO) ? 1 : rd8(rules_scratch_fourth);
    wr8(actor_ailment_timers + 2 + who, turns);
    return W(HI(eighth), turns);
}

/*
 * @routine C0:4F1E StatusActMagicLost
 * WHAT IT DOES: Has an actor flinch from the loss of magic points.
 * HOW: The same acts as for damage; the stronger one when the loss is above a quarter of the most magic
 * points. An actor held by an ailment does nothing.
 * WAITS: no.
 * Entry: the actor record's offset; the loss at $0389. Exit: A, of which only the high byte counts, that of
 * the ailments.
 */
u16 StatusActMagicLost(u16 who)
{
    u16 conditions = rd16(actor_condition_now + who);
    u8 quarter;

    if (conditions & CANNOT_MOVE) {
        return conditions;
    }
    wr8(rules_scratch, ACT_ENEMY_STRUCK);
    if (rd8(actor_marks + who) & HERO_OR_SPECIAL) {
        wr8(rules_scratch, ACT_HERO_STRUCK);
    }
    quarter = rd8(object_magic_points_most + who) >> 2;
    if (quarter < rd8(blow_strength)) {
        (void)inc8(rules_scratch);
    }
    StatusActSet(rd8(rules_scratch), who);
    wr8(actor_ailment_timers + 2 + who, 3);
    return W(HI(conditions), 3);
}

/*
 * @routine C0:4F4F StatusActHealed
 * WHAT IT DOES: Has an actor show that it was healed.
 * HOW: Act $2B for a character or a special enemy, $12 for the others. An actor held by an ailment does
 * nothing.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: A, of which only the high byte counts, that of the ailments.
 */
u16 StatusActHealed(u16 who)
{
    u16 conditions = rd16(actor_condition_now + who);

    if (conditions & CANNOT_MOVE) {
        return conditions;
    }
    if (rd8(actor_marks + who) & HERO_OR_SPECIAL) {
        StatusActSet(ACT_HERO_HEALED, who);
    } else {
        StatusActSet(ACT_ENEMY_HEALED, who);
    }
    return conditions;
}

/*
 * @routine C0:4F6E StatusActSet
 * WHAT IT DOES: Sets the act an actor does next.
 * HOW: Not while a number is still to be shown over its head.
 * WAITS: no.
 * Entry: the act and the actor record's offset. Exit: nothing.
 */
void StatusActSet(u8 act, u16 who)
{
    if (rd8(actor_show_number + who) == 0) {
        wr8(actor_act + who, act);
    }
}
