/* An actor's turn in the fighting rules: what has happened to it, and what its mover is told. */
#include "som.h"

/* The actor's record starts at $E000 plus its offset, $200 bytes each: the three characters, then
   three enemies. */
enum {
    RECORDS = 0x1FFF,
    RULES_PAGE = 0x0300,        /* the rules' direct page */
    MODE_REFRESH = 0xFF,

    /* the answer: its number is the low byte of A */
    ANSWER_NOTHING = 0,
    ANSWER_NUMBER = 1,          /* X: how it is shown, Y: the number over the actor's head */
    ANSWER_ACT = 2,             /* A's high byte: the act */
    ANSWER_PARTY = 3,           /* the display of the party's points is out of date */
    ANSWER_LOOK = 4,            /* X: what of the look has changed */

    /* $E1FB */
    IS_HERO = 0x80,
    ACTED_ON = 0x02,
    TELL_SPRITES = 0x08,
    /* $E060 */
    STATE_VANISHING = 0x20,
    STATE_HELD = 0x40,
    STATE_BITS = 0xE0
};

/*
 * @routine C0:3A3A StatusActorRefresh
 * WHAT IT DOES: The short form of an actor's turn: brings its conditions and look up to date.
 * HOW: With no player at the pads the first one is given the first character. Then the new conditions
 * are taken in, and if something of the look has changed the answer says so.
 * WAITS: no.
 * Entry: the actor record. Exit: the answer in A, 0 or 4, with X the changes for 4, and Y as the last
 * step leaves it.
 */
struct r_a16_x16_y16 StatusActorRefresh(u16 who)
{
    struct r_a16_x16_y16 done;
    u8 changes;

    who &= RECORDS;
    wr16(rules_second, who);
    wr8(rules_second_number, HI(who) >> 1);
    if (rd8(player_hero_bits) == 0 && rd8(player_hero_bits + 1) == 0 && rd8(player_hero_bits + 2) == 0) {
        wr8(player_hero_bits, 0x81);
        wr8(object_player, 1);
    }
    /* Y means nothing here; the next step replaces it */
    done = StatusAilmentsEnforce(who, 0);
    done = StatusActorNewConditions(done.a, done.x);
    changes = rd8(actor_changes + done.x);
    if (changes != 0) {
        wr8(actor_changes + done.x, 0);
        done.x = W(HI(done.a), changes);
        done.a = W(HI(done.a), ANSWER_LOOK);
    } else {
        done.a = W(HI(done.a), ANSWER_NOTHING);
    }
    StatusActorTurnEnd(LO(done.a));
    return done;
}

/*
 * @routine C0:3A79 StatusActorTurn
 * WHAT IT DOES: Settles once a frame what has happened to an actor in the fight.
 * HOW: Mode $FF is the short form. Else: an actor that has been vanishing for 64 turns is let go of; one
 * that is still to wait ($E1F8) gets nothing this turn, and at the wait's end the marks of who hit it
 * are cleared; one that has been acted on or has other marks goes to StatusActorMarked, and all others
 * to StatusActorFullTurn.
 * WAITS: no.
 * Entry: the mode, the actor record, and Y, handed through. Exit: the answer's number in A's low byte
 * and its details in A's high byte, X and Y.
 */
struct r_a16_x16_y16 StatusActorTurn(u8 mode, u16 who, u16 y)
{
    struct r_a16_y16 marked;
    u8 marks;

    if (mode == MODE_REFRESH) {
        return StatusActorRefresh(who);
    }
    wr16(blow_strength_kept, 0);
    who &= RECORDS;
    wr16(rules_second, who);
    wr8(rules_second_number, HI(who) >> 1);

    if (rd8(object_effect + who) == STATE_VANISHING) {
        (void)inc8(actor_effect_turns + who);
        if (rd8(actor_effect_turns + who) == 64) {
            wr8(object_effect + who, 0);
            wr8(actor_effect_turns + who, 0);
        }
    } else {
        wr8(actor_effect_turns + who, 0);
    }

    if (rd8(actor_rest + who) != 0) {
        if (dec8(actor_rest + who) == 0) {
            wr8(menu_actor_hit_by + who, 0);
        }
        StatusActorTurnEnd(ANSWER_NOTHING);
        return (struct r_a16_x16_y16){ W(LO(who), ANSWER_NOTHING), who, y };
    }
    marks = rd8(actor_marks + who);
    if (!(marks & 0x36)) {
        return StatusActorFullTurn(who, y);
    }
    marked = StatusActorMarked(W(LO(who), marks), who, y);
    return (struct r_a16_x16_y16){ marked.a, who, marked.y };
}

/*
 * @routine C0:3AC8 StatusActorMarked
 * WHAT IT DOES: The turn of an actor that carries a mark of having been acted on.
 * HOW: An actor in no special state, or held, loses the mark and is told to do act 0. The same goes for
 * one whose attacker is an actor of kind $EA still in play. Otherwise the mark of an opened chest is
 * taken away and there is nothing to say.
 * WAITS: no.
 * Entry: the marks in A's low byte, the actor record's offset, Y, handed through. Exit: the answer in A;
 * Y, the attacker's record if it was looked at.
 */
struct r_a16_y16 StatusActorMarked(u16 marks, u16 who, u16 y)
{
    u8 rest = HI(marks);
    u8 state, attacker;

    if (marks & ACTED_ON) {
        state = rd8(object_effect + who);
        if (state == STATE_HELD || !(state & STATE_BITS)) {
            wr8(actor_marks + who, (u8)(rd8(actor_marks + who) & ~ACTED_ON));
            StatusActorTurnEnd(ANSWER_ACT);
            return (struct r_a16_y16){ ANSWER_ACT, y };
        }
    }
    attacker = rd8(actor_attacker + who);
    if (!(attacker & 0x80)) {
        rest = (u8)(attacker << 1);
        y = W(rest, 0);
        if (rd8(member_kind + y) == 0xEA && rd8(member_in_use + y) != 0) {
            StatusActorTurnEnd(ANSWER_ACT);
            return (struct r_a16_y16){ ANSWER_ACT, y };
        }
    }
    wr8(actor_marks + who, rd8(actor_marks + who) & 0xFB);
    StatusActorTurnEnd(ANSWER_NOTHING);
    return (struct r_a16_y16){ W(rest, ANSWER_NOTHING), y };
}

/*
 * @routine C0:3B08 StatusActorTurnEnd
 * WHAT IT DOES: The common end of an actor's turn; the answer goes to the caller as it is.
 * HOW: The original tests the answer for 0 and returns either way in the same manner.
 * WAITS: no.
 * Entry: the answer's number. Exit: nothing.
 */
void StatusActorTurnEnd(u8 answer)
{
    (void)answer;
}

/* Hands an answer to the turn's caller. */
static struct r_a16_x16_y16 answer_with(u16 answer, u16 x, u16 y)
{
    StatusActorTurnEnd(LO(answer));
    return (struct r_a16_x16_y16){ answer, x, y };
}

/*
 * @routine C0:3B16 StatusActorFullTurn
 * WHAT IT DOES: The whole turn of an actor: conditions, blows, timers, damage and healing, and what of
 * all that the code that moves the actor must hear first.
 * HOW: Runs the steps one after the other. Then it looks, in this order, for: an act that is waiting
 * ($E1E5), a number to show ($E175), a character's death as act $2F or his return as $2B, condition $10
 * as act $0F or, for a plain enemy, $0A, a change of the look, and for a character a change of the
 * party's points. One answer a turn; the others keep until the next. An act and a number wait while a
 * grave condition has just begun or ended.
 * WAITS: no.
 * Entry: the actor record's offset, and Y. Exit: the answer as for StatusActorTurn.
 */
struct r_a16_x16_y16 StatusActorFullTurn(u16 who, u16 y)
{
    struct r_x16_y16 at = StatusLeavePlaceMark(who, y);
    struct r_a16_x16_y16 on;
    u8 state, marks, changes;
    bool look_at_look = true;

    who = at.x;
    y = at.y;
    if (rd8(actor_condition_now + who) & 0x80) {
        y = StatusPadsTurn().y;
    }
    on = StatusAilmentsEnforce(who, y);
    at = StatusBlowsTaken(on.x, on.y);
    y = StatusTimers(at.x, at.y);
    who = rd16(rules_second);
    on = StatusAilmentsEnforce(who, y);
    on = StatusPointsSettle(on.a, on.x, on.y);
    on = StatusActorTellSprites(on.a, on.x, on.y);
    who = on.x;

    marks = rd8(actor_marks + who);
    if (marks & ACTED_ON) {
        struct r_a16_y16 marked = StatusActorMarked(W(HI(on.a), marks), who, on.y);

        return (struct r_a16_x16_y16){ marked.a, who, marked.y };
    }

    state = rd8(object_effect + who);
    if (state != STATE_HELD && (state & STATE_BITS)) {
        look_at_look = false;
    }

    if (look_at_look) {
        u16 now = rd16(actor_condition_now + who);
        u16 then = rd16(actor_condition_before + who);

        if (!((now ^ then) & 0xD760)) {
            if (!(rd8(actor_act + who) & 0x80)) {
                then = rd16(actor_condition_before + who);
                now = rd16(actor_condition_now + who);
                if (!((now | then) & 0xC570)) {
                    u8 act = rd8(actor_act + who);

                    wr8(actor_act + who, 0xFF);
                    return answer_with(W(act, ANSWER_ACT), who, on.y);
                }
                wr8(actor_act + who, 0xFF);
            }
            if (rd8(actor_show_number + who) != 0) {
                u16 number = rd16(actor_number + who);
                u8 manner = rd8(actor_show_number + who);

                wr8(actor_show_number + who, 0);
                return answer_with(W(0, ANSWER_NUMBER), manner, number);
            }
        }

        then = rd16(actor_condition_before + who);
        if (!(then & 0x4560)) {
            u8 flags = rd8(actor_shields + who);

            if (flags & 0x08) {
                wr8(actor_shields + who, flags & 0xF7);
                if (rd8(actor_condition_now + 1 + who) & 0x80) {
                    return answer_with(W(0x2F, ANSWER_ACT), who, on.y);
                }
                return answer_with(W(0x2B, ANSWER_ACT), who, on.y);
            }
            flags = rd8(actor_shields + who);
            if (flags & 0x01) {
                wr8(actor_shields + who, flags & 0xFE);
                if (rd8(actor_condition_now + who) & 0x10) {
                    if (rd8(actor_marks + who) & 0x81) {
                        return answer_with(W(0x0F, ANSWER_ACT), who, on.y);
                    }
                    return answer_with(W(0x0A, ANSWER_ACT), who, on.y);
                }
            }
        }

        on = StatusActorNewConditions(then, who);
        who = on.x;
        changes = rd8(actor_changes + who);
        if (changes != 0) {
            wr8(actor_changes + who, 0);
            return answer_with(W(HI(on.a), ANSWER_LOOK), W(HI(on.a), changes), on.y);
        }
    }

    if (rd8(actor_marks + who) & IS_HERO) {
        u8 party = rd8(rules_flags);

        wr8(rules_flags, party & 0xBF);
        if (party & 0x40) {
            return answer_with(W(HI(on.a), ANSWER_PARTY), who, on.y);
        }
    }
    return answer_with(W(HI(on.a), ANSWER_NOTHING), who, on.y);
}

/*
 * @routine C0:3E80 StatusActorNewConditions
 * WHAT IT DOES: Takes in that an actor's conditions or looks have changed.
 * HOW: If the look or the values are marked as changed the values are worked out anew. If the conditions
 * have changed: a character that has died or come back ($8000) gets the mark for act $2F or $2B. Of those
 * that were not there before, one of $4160 sets the mark of having been acted on. A new
 * one of $4160, or for an actor no player moves of $5760, sets the mark that the sprite code is to be
 * told. Then the conditions are kept as the old ones.
 * WAITS: no.
 * Entry: A's high byte, handed through, and the actor record's offset. Exit: A, of which only the high
 * byte counts: the conditions, or what came in; X, the offset; Y, the changed conditions or 0.
 */
struct r_a16_x16_y16 StatusActorNewConditions(u16 a, u16 who)
{
    u16 changed, begun, now;

    if (rd8(actor_changes + who) & 0x05) {
        struct r_a16_x16_y16 done;

        wr8(actor_weapon_magic_left + who, 0);
        /* Y means nothing here; it is replaced below */
        done = StatusActorUpdate(who, 0, RULES_PAGE);
        a = done.a;
        who = done.x;
    }
    if (!(rd8(actor_changes + who) & 0x02) || (rd8(actor_marks + who) & 0x40)) {
        return (struct r_a16_x16_y16){ a, who, 0 };
    }

    now = rd16(actor_condition_now + who);
    changed = now ^ rd16(actor_condition_before + who);
    if ((changed & 0x8000) && (rd16(actor_changes + who) & 0x8000)) {
        set16(actor_shields + who, 0x0008);
    }
    begun = changed & rd16(actor_condition_now + who);
    wr16(rules_new_conditions, begun);
    if (begun & 0x4160) {
        set16(actor_marks + who, ACTED_ON);
    }
    if (rd16(object_player + who) & 0x000F) {
        if (begun & 0x4160) {
            set8(actor_marks + who, TELL_SPRITES);
        }
    } else if (begun & 0x5760) {
        set8(actor_marks + who, TELL_SPRITES);
    }
    now = rd16(actor_condition_now + who);
    wr16(actor_condition_before + who, now);
    return (struct r_a16_x16_y16){ now, who, changed };
}

/*
 * @routine C0:3F08 StatusActorTellSprites
 * WHAT IT DOES: Tells the sprite code once that a grave condition has begun in an actor.
 * HOW: Takes the mark away and calls the sprite code with 1 for a character and 2 for an enemy. The
 * Japanese version does not call while the actor's script has eleven or more returns stacked.
 * WAITS: no.
 * Entry: A's high byte, handed through, the actor record's offset, Y, handed through. Exit: A, of which
 * only the high byte counts, X, the offset, and Y, the sprite code's if it was called.
 */
struct r_a16_x16_y16 StatusActorTellSprites(u16 a, u16 who, u16 y)
{
    struct r_a16_y16 told;
    u8 marks = rd8(actor_marks + who);
    u8 side;

    if (!(marks & TELL_SPRITES)) {
        return (struct r_a16_x16_y16){ a, who, y };
    }
    wr8(actor_marks + who, (u8)(marks & ~TELL_SPRITES));
#if JP
    if (rd8(actor_script_returns + who) >= 0x0B) {
        return (struct r_a16_x16_y16){ a, who, y };
    }
#endif
    side = (rd8(actor_marks + who) & IS_HERO) ? 1 : 2;
    told = ActorDoorScriptInterrupt(W(HI(a), side), who);
    return (struct r_a16_x16_y16){ told.a, rd16(rules_second), told.y };
}
