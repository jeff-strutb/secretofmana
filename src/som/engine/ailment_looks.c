/* What an actor's ailments make of its look: the shape of its body and of what it holds. */
#include "som.h"

enum {
    RULES_PAGE = 0x0300,        /* the rules' direct page */
    IS_HERO = 0x80,             /* $E1FB */
    HOLDS_LOOK = 0x40,
    SPECIAL = 0x01,
    BIT_5 = 0x20,               /* $E190 */
    PETRIFIED = 0x40,
    BIT_8 = 0x01,               /* $E191 */
    TINY = 0x02,
    IN_BARREL = 0x04,
    OTHER_SHAPE = 0x08,
    MOOGLE = 0x10,
    BIT_14 = 0x40,
    DEAD = 0x80,
    BODY_CHANGED = 0x01,        /* $E1FA */
    HELD_CHANGED = 0x04,
    ALL_CHANGED = 0x07,
    BOTH_WEAPONS = 0x80         /* $E1E4: the second number of what is held counts */
};

/* The shape of one of the three characters. $03A4 is 1 while he is tiny. */
static u8 hero_shape(u16 who)
{
    u8 ailments = rd8(actor_condition_now + who);
    u8 shape;

    if (ailments & PETRIFIED) {
        return (u8)(0xEC + rd8(rules_scratch));
    }
    if (ailments & BIT_5) {
        return (u8)(0xEE + rd8(rules_scratch));
    }
    ailments = rd8(actor_condition_now + 1 + who);
    if (ailments & DEAD) {
        return (u8)(rd8(rules_second_number) + 0xE4);
    }
    if (ailments & MOOGLE) {
        wr8(rules_scratch_second, (u8)(rd8(actor_name + who) + 0x70));
        if (rd8(rules_scratch) != 0) {
            shape = rd8(rules_scratch_second);
            wr8(rules_scratch_second, (u8)(shape + 3));
        }
        return rd8(rules_scratch_second);
    }
    if (rd8(rules_scratch) != 0) {
        return (u8)(rd8(actor_name + who) + 0x76);
    }
    return rd8(actor_name + who);
}

/*
 * @routine C8:E52F StatusLookSetBody
 * WHAT IT DOES: Gives an actor the shape that goes with its ailments.
 * HOW: The character: $EC petrified and $EE with bit 5, one more if tiny; $E4 and his number dead; his own
 * shape plus $70 as a moogle, $73 as a tiny one, $76 tiny; else his own. Another actor keeps its shape when
 * dead, has $83 with bit 5, and with bit 11 one of eight by lot, for which its values and what it holds are
 * worked out anew; else its own. A changed shape is marked in $E1FA.
 * WAITS: no.
 * Entry: A's high byte, handed through, the actor record's offset (also at $0385), and Y, handed through.
 * Exit: A, of which only the high byte means anything, the offset, and Y; the new values change them.
 */
struct r_a16_x16_y16 StatusLookSetBody(u16 a, u16 who, u16 y)
{
    struct r_a16_x16_y16 done = { a, who, y };
    u8 ailments, shape, pick;

    wr8(rules_scratch, 0);
    if (rd8(actor_condition_now + 1 + who) & TINY) {
        (void)inc8(rules_scratch);
    }
    if (rd8(actor_marks + who) & IS_HERO) {
        shape = hero_shape(who);
    } else {
        ailments = rd8(actor_condition_now + 1 + who);
        if (ailments & DEAD) {
            done.a = W(HI(a), ailments);
            return done;
        }
        if (rd8(actor_condition_now + who) & BIT_5) {
            shape = 0x83;
        } else if (!(rd8(actor_condition_now + 1 + who) & OTHER_SHAPE)) {
            shape = rd8(actor_name + who);
        } else {
            pick = StatusRandomByteFar() & 7;
            shape = rd8(changed_enemy_shapes + pick);
            who = rd16(rules_second);
            wr8(object_body_kind + who, shape);
            set8(actor_changes + who, ALL_CHANGED);
            done = StatusActorUpdate(who, y, RULES_PAGE);
            wr8(rules_scratch, rd8(actor_first_weapon + done.x));
            if (rd8(actor_weapon_in_hand + 1 + done.x) & BOTH_WEAPONS) {
                wr8(rules_scratch, rd8(actor_second_weapon + done.x));
            }
            shape = rd8(rules_scratch);
            wr8(actor_weapon_in_hand + done.x, shape);
            StatusLookNothing();
            done.a = W(HI(done.a), shape);
            return done;
        }
    }

    if (shape != rd8(object_body_kind + who)) {
        wr8(object_body_kind + who, shape);
        shape = rd8(actor_changes + who) | BODY_CHANGED;
        wr8(actor_changes + who, shape);
    }
    done.a = W(HI(a), shape);
    return done;
}

/*
 * @routine C8:E5F2 StatusLookNothing
 * WHAT IT DOES: Nothing: the end of the two routines on either side of it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusLookNothing(void)
{
}

/*
 * @routine C8:E5FB StatusLookSetHeldFar
 * WHAT IT DOES: Gives an actor the held thing that goes with its ailments; the far way in.
 * HOW: A call. The high byte of A, which that routine hands through, is wanted by nobody here.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusLookSetHeldFar(u16 who)
{
    (void)StatusLookSetHeld(0, who);
}

/* Whether an actor is a character or one of the special enemies, which have held things of their own. */
static bool hero_or_special(u16 who)
{
    return (rd8(actor_marks + who) & (IS_HERO | SPECIAL)) != 0;
}

/*
 * @routine C8:E5FF StatusLookSetHeld
 * WHAT IT DOES: Gives an actor the number of what it holds, or of the picture that stands in its place, by
 * its ailments.
 * HOW: Numbers of $F1 and up stand for ailments; one set is for characters and special enemies, another or
 * none for the rest. A character who has just died gets $FF, and $1E in $E1B9 as a delay after which the
 * timers give him $F1. With bit 8 there are three pictures by the level at $039D, below 4, below 8 and
 * above. Without any such ailment it is $FA for a tiny actor, else the actor's weapon, the second of two if
 * the top bit of $E1E4 is set. An actor with bit 6 of $E1FB, or a dead special enemy, keeps what it has. A
 * changed number is marked in $E1FA.
 * WAITS: no.
 * Entry: A's high byte, handed through, and the actor record's offset. Exit: A, of which only the high byte
 * means anything; it becomes the high byte of the ailments where they are looked at as a word.
 */
u16 StatusLookSetHeld(u16 a, u16 who)
{
    u8 high = HI(a);
    u8 marks = rd8(actor_marks + who);
    u8 ailments, held;

    if (marks & HOLDS_LOOK) {
        StatusLookNothing();
        return W(high, marks);
    }
    wr8(rules_scratch, 0);
    ailments = rd8(actor_condition_now + 1 + who);
    if (ailments & DEAD) {
        marks = rd8(actor_marks + who);
        if (marks & IS_HERO) {
            held = 0xF1;
            if (rd8(rules_ailments_begun + 1) != 0) {
                wr8(actor_look_timer + who, 0x1E);
                wr8(actor_show_number + who, 0);
                held = 0xFF;
            }
        } else if (marks & SPECIAL) {
            return W(high, marks);
        } else {
            held = 0;
        }
    } else {
        if (ailments & TINY) {
            (void)inc8(rules_scratch);
        }
        if (ailments & BIT_14) {
            held = hero_or_special(who) ? (u8)(0xFD + rd8(rules_scratch)) : 0xF6;
        } else if (ailments & BIT_8) {
            u8 level;

            wr8(rules_scratch_second, 0xF7);
            if (!hero_or_special(who)) {
                wr8(rules_scratch_second, 0xF2);
            }
            wr8(rules_scratch, 0);
            level = rd8(magic_level);
            if (level >= 4) {
                (void)inc8(rules_scratch);
                if (level >= 8) {
                    (void)inc8(rules_scratch);
                }
            }
            held = rd8(rules_scratch);
            held = (u8)(held + rd8(rules_scratch_second));
        } else {
            u16 both = rd16(actor_condition_now + who);

            high = HI(both);
            if (both & (MOOGLE << 8 | PETRIFIED | BIT_5)) {
                held = hero_or_special(who) ? 0xF1 : 0;
            } else if (rd8(actor_condition_now + 1 + who) & IN_BARREL) {
                held = hero_or_special(who) ? (u8)(0xFB + rd8(rules_scratch)) : 0xF5;
            } else if (rd8(rules_scratch) != 0) {
                held = 0xFA;
            } else if (rd8(actor_weapon_in_hand + 1 + who) & BOTH_WEAPONS) {
                held = rd8(actor_second_weapon + who);
            } else {
                held = rd8(actor_first_weapon + who);
            }
        }
    }

    if (held != rd8(actor_weapon_in_hand + who)) {
        wr8(actor_weapon_in_hand + who, held);
        held = HELD_CHANGED | rd8(actor_changes + who);
        wr8(actor_changes + who, held);
    }
    return W(high, held);
}
