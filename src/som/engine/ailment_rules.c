/* The ailments of an actor: which of them hold, which shut out others, and how long they last. */
#include "som.h"

/* Bits of the word at $E190 of an actor's record. */
enum {
    FALL_BITS = 0x0003,         /* down for a moment; no ailment */
    BIT_2 = 0x0004,
    BIT_3 = 0x0008,
    ASLEEP = 0x0010,
    BIT_5 = 0x0020,
    PETRIFIED = 0x0040,
    MOOGLE = 0x1000,
    OTHER_SHAPE = 0x0800,       /* an enemy's; its shape is drawn by lot */
    IN_BARREL = 0x0400,
    BIT_13 = 0x2000,            /* this and the next take hit points one by one */
    BIT_14 = 0x4000,
    DEAD = 0x8000
};

enum {
    RULES_PAGE = 0x0300,        /* the rules' direct page */
    IS_HERO = 0x80,             /* $E1FB */
    ACTED_ON = 0x0002,
    AILMENTS_CHANGED = 0x0002,  /* $E1FA */
    PARTY_CHANGED = 0x40,       /* $0380 */
    NO_ACT = 0xFF,              /* $E1E5 */
    SHORTEST_TIME = 20
};

/* How long the ailments that have just begun will last: a quarter of the strength they came with, less half
   of the actor's defence against magic. */
static u8 ailment_time(u16 who)
{
    u16 left;
    u8 time;

    wr16(rules_scratch, rd16(actor_magic_defence + who) >> 1);
    left = rd16(rules_strength) >> 2;
    left = (u16)(left - rd16(rules_scratch));
    time = (left & 0x8000) ? 0 : LO(left);
    return time < SHORTEST_TIME ? SHORTEST_TIME : time;
}

/* Starts the timers of the groups of ailments that have a new one at $0398. */
static void start_timers(u16 who)
{
    u8 begun;

    wr8(rules_effect_time, ailment_time(who));
    begun = rd8(rules_ailments_begun + 1);
    if (begun & 0x60) {
        wr8(actor_ailment_timers + 4 + who, rd8(rules_effect_time));
        begun = rd8(rules_ailments_begun + 1);
    }
    if (begun & 0x1C) {
        wr8(actor_ailment_timers + 3 + who, rd8(rules_effect_time));
    }
    if (rd16(rules_ailments_begun) & 0x0180) {
        wr8(actor_ailment_timers + 1 + who, rd8(rules_effect_time));
    }
    if (rd8(rules_ailments_begun) & 0x7C) {
        wr8(actor_ailment_timers + who, rd8(rules_effect_time));
    }
}

/*
 * @routine C8:E301 StatusAilmentsEnforce
 * WHAT IT DOES: Puts an actor's ailments into force: the ones a blow or a trap has just given, and any other
 * change since the last time.
 * HOW: The new ones at $039A, without those the actor is guarded against, join the word at $E190. $E1EE holds
 * the ailments that were in force before; if nothing differs that is all. Else $0398 gathers what has begun
 * and $03AE what has ended. The end of death makes a fresh start. Death takes all other ailments away.
 * Then the rules of what shuts out what are applied, and what is left of the new ones gets its time: a
 * quarter of the strength at $0396 less half the defence against magic, 20 at least, of which only the low
 * byte is kept. At the end of an ailment of bit 7 the pads are given back their normal setup. The actor's
 * values, shape and weapon's look are worked out again, and unless the whole party is without hit points
 * the messages are made.
 * WAITS: no.
 * Entry: the actor record's offset, and Y, handed through. Exit: A, of which only the high byte means
 * anything, 0 if nothing has changed; X, the offset; Y as the last step leaves it.
 */
struct r_a16_x16_y16 StatusAilmentsEnforce(u16 who, u16 y)
{
    struct r_a16_x16_y16 done;
    u16 begun, now, ended;
    u8 last;

    wr16(rules_ailments_begun, 0);
    begun = rd16(rules_ailments_given);
    begun |= rd16(rules_ailments_begun);
    wr16(rules_ailments_begun, begun);
    now = (u16)~rd16(actor_guarded_ailments + who);
    wr16(rules_scratch, now);
    begun = now & rd16(rules_ailments_begun);
    wr16(rules_ailments_begun, begun);
    wr16(rules_ailments_given, 0);
    now = begun | rd16(actor_condition_now + who);
    now &= rd16(rules_scratch);
    wr16(actor_condition_now + who, now);

    begun = rd16(actor_condition_in_force + who);
    wr16(rules_scratch_second, begun);
    begun = (begun ^ (u16)~FALL_BITS) & rd16(actor_condition_now + who);
    begun |= rd16(rules_ailments_begun);
    wr16(rules_ailments_begun, begun);
    now = rd16(actor_condition_now + who) & (u16)~FALL_BITS;
    if (now != rd16(actor_condition_in_force + who)) {
        set16(actor_changes + who, AILMENTS_CHANGED);
    } else if (rd16(rules_ailments_begun) == 0) {
        return (struct r_a16_x16_y16){ 0, who, y };
    }

    wr16(rules_life_unchanged, 0xFFFF);
    ended = (u16)~rd16(actor_condition_now + who);
    ended &= rd16(actor_condition_in_force + who);
    wr16(ended_ailments_or_spell_y, ended);
    if (ended & DEAD) {
        struct r_x16_y16 risen = StatusAilmentsRise(who, y);

        who = risen.x;
        y = risen.y;
    }
    now = rd16(actor_condition_now + who);
    if (now & DEAD) {
        wr16(actor_condition_now + who, DEAD);
        wr16(rules_ailments_begun, rd16(rules_ailments_begun) & DEAD);
    }
    if (rd16(rules_ailments_begun) & DEAD) {
        wr16(rules_ailments_begun, DEAD);
        wr16(actor_condition_now + who, DEAD);
        wr16(rules_life_unchanged, 0);
    }
    wr16(actor_condition_in_force + who, rd16(actor_condition_now + who) & (u16)~FALL_BITS);

    StatusAilmentsLowGroup(who);
    StatusAilmentsShapeGroup(who);
    StatusAilmentsDrainGroup(who);
    begun = rd16(rules_ailments_begun);
    begun &= rd16(actor_condition_now + who);
    wr16(rules_ailments_begun, begun);
    if (begun & (BIT_14 | IN_BARREL | 0x0100 | PETRIFIED | BIT_5)) {
        set16(actor_marks + who, ACTED_ON);
    }
    start_timers(who);

    if (rd8(rules_life_unchanged) == 0) {
        wr8(actor_act + who, NO_ACT);
    }
    if (rd8(ended_ailments_or_spell_y) & 0x80) {
        y = StatusPadsTurnFar().y;
    }
    done = StatusActorUpdate(who, y, RULES_PAGE);
    wr8(actor_look_timer + done.x, 5);
    done = StatusLookSetBody(W(HI(done.a), 5), done.x, done.y);
    done.a = StatusLookSetHeld(done.a, done.x);
    set8(rules_flags, PARTY_CHANGED);

    /* Y keeps the hit points that were looked at last */
    last = rd8(object_state);
    if (last != 0) {
        done.y = rd16(object_hit_points);
        if (done.y != 0) {
            done.a = TextSayAilments(W(HI(done.a), last), done.x);
            return done;
        }
    }
    last = rd8(girl_state);
    if (last != 0) {
        done.y = rd16(girl_hit_points);
        if (done.y != 0) {
            done.a = TextSayAilments(W(HI(done.a), last), done.x);
            return done;
        }
    }
    last = rd8(sprite_child_state);
    if (last != 0) {
        done.y = rd16(sprite_child_hit_points);
        if (done.y != 0) {
            done.a = TextSayAilments(W(HI(done.a), last), done.x);
            return done;
        }
    }
    done.a = W(HI(done.a), last);
    return done;
}

/*
 * @routine C8:E441 StatusAilmentsRise
 * WHAT IT DOES: Gives an actor that is no longer dead a fresh start.
 * HOW: All ailments, damage and magic points still to come are forgotten. A character's script is started
 * again from its beginning, unless a player has the character. That last test has a bug: it takes the low
 * three bits of the numbers $D9, $DA and $DB themselves, the addresses of the bytes that say who has whom,
 * and not of what is there. So the first two characters always count as led by a player and the third never
 * does.
 * WAITS: no.
 * Entry: the actor record's offset, and Y, handed through. Exit: the offset, and Y, which starting the script
 * changes.
 */
struct r_x16_y16 StatusAilmentsRise(u16 who, u16 y)
{
    enum { FIRST_PLAYER = 0xD9, LAST_PLAYER = 0xDB, HERO_SCRIPTS = 0x80 };
    struct r_x16_y16 same = { who, y }, risen;
    u8 hero_bit;

    wr16(rules_ailments_begun, 0);
    wr16(actor_condition_now + who, 0);
    wr16(rules_life_unchanged, 0);
    wr16(actor_damage + who, 0);
    wr16(actor_magic_loss + who, 0);
    if (!(rd8(actor_marks + who) & IS_HERO)) {
        return same;
    }

    hero_bit = (u8)(rd8(rules_second_number) + 1);
    if (hero_bit == 3) {
        hero_bit = 4;
    }
    wr8(rules_scratch_fifth, hero_bit);
    for (u8 player = FIRST_PLAYER; player <= LAST_PLAYER; player++) {
        if ((player & 7) == rd8(rules_scratch_fifth)) {
            return same;
        }
    }
    risen.y = ActorDoorScriptStart((u8)(rd8(rules_second_number) + HERO_SCRIPTS), who).y;
    risen.x = rd16(rules_second);
    return risen;
}

/*
 * @routine C8:E487 StatusAilmentsLowGroup
 * WHAT IT DOES: Of the ailments in bits 2 to 6 only the gravest is left, and it shuts out others too.
 * HOW: Looks from bit 6 down and clears with one mask for each. A petrified actor also loses half of its hit
 * points, with one added. Bit 4 is noted in $E1B1 for the act that goes with it.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusAilmentsLowGroup(u16 who)
{
    u16 now = rd16(actor_condition_now + who);

    if (now & PETRIFIED) {
        wr16(actor_condition_now + who, now & 0x9AC0);
        wr16(object_hit_points + who, rd16(object_hit_points + who) >> 1);
        (void)inc16(object_hit_points + who);
    } else if (now & BIT_5) {
        wr16(actor_condition_now + who, now & 0x9AE0);
    } else if (now & ASLEEP) {
        wr16(actor_condition_now + who, now & 0xFBF0);
        set16(actor_shields + who, 0x0001);
    } else if (now & BIT_3) {
        wr16(actor_condition_now + who, now & 0xFBF0);
    } else if (now & BIT_2) {
        wr16(actor_condition_now + who, now & 0xFFFC);
    }
}

/*
 * @routine C8:E4D7 StatusAilmentsShapeGroup
 * WHAT IT DOES: Settles the ailments that give an actor another shape against each other and the rest.
 * HOW: A moogle is nothing else of that kind. The shape by lot gives way to a tiny, petrified or bit 5 actor,
 * else it shuts out nearly all others. The barrel gives way to any of $617B.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusAilmentsShapeGroup(u16 who)
{
    u16 now = rd16(actor_condition_now + who);

    if (now & MOOGLE) {
        wr16(actor_condition_now + who, now & 0x92FF);
    } else if (now & OTHER_SHAPE) {
        if (now & 0x0260) {
            wr16(actor_condition_now + who, now & (u16)~OTHER_SHAPE);
        } else {
            wr16(actor_condition_now + who, now & 0x9A13);
        }
    } else if ((now & IN_BARREL) && (now & 0x617B)) {
        wr16(actor_condition_now + who, now & (u16)~IN_BARREL);
    }
}

/*
 * @routine C8:E50F StatusAilmentsDrainGroup
 * WHAT IT DOES: Settles the two ailments that take hit points one by one.
 * HOW: Bit 14 shuts out bit 13, the barrel and bit 8. Bit 13 gives way to $1860: moogle, other shape,
 * petrified and bit 5.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusAilmentsDrainGroup(u16 who)
{
    u16 now = rd16(actor_condition_now + who);

    if (now & BIT_14) {
        wr16(actor_condition_now + who, now & 0xDAFF);
    } else if ((now & BIT_13) && (now & 0x1860)) {
        wr16(actor_condition_now + who, now & (u16)~BIT_13);
    }
}
