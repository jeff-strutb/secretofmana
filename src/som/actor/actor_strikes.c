/*
 * Who hits whom. An actor's record holds boxes of four signed bytes each: the middle, across and down from
 * the actor's place, then half the width and half the height. $C0 is the box that strikes, $C8 the body
 * and $CC the guard. They are laid out as words, on the map: the striking box at $0256, the body at $0246,
 * the guard at $024E, each across, down, half width, half height. In $59 of a record there is a bit for
 * each one that has struck it, in $5A one for each it has struck.
 */
#include "som.h"

enum { HEROES = 3, FIRST_HERO = 0xE000 };

/* The record of character `number`. Its bytes are swapped, so one of $100 and more gives nonsense. */
static u16 hero_record(u16 number)
{
    u16 swapped = (u16)(number << 8 | number >> 8);

    return (u16)((u16)(swapped << 1) + FIRST_HERO);
}

/* Lays a box out as four words with their signs. */
static void spread_box(u32 box, u16 record, u32 words)
{
    u16 i;

    for (i = 0; i < 4; i++) {
        u8 value = rd8(box + (u16)(record + i));

        wr16(DP(words, i * 2), (u16)(s16)(s8)value);
    }
}

/* Moves the middle of a box to the place in $025E and $0260. */
static void place_box(u32 across, u32 down)
{
    u16 at = rd16(remainder);
    u16 off = rd16(across);

    wr16(across, (u16)(at + off));
    at = rd16(remainder_high);
    off = rd16(down);
    wr16(down, (u16)(at + off));
}

/* The place of an enemy, height taken off, to $025E and $0260. */
static void note_enemy_place(u16 self)
{
    u16 height, down;

    wr16(remainder, rd16(actor_map_x + self));
    height = rd16(actor_altitude + self);
    down = rd16(actor_map_y + self);
    wr16(remainder_high, (u16)(down - (height >> 1)));
}

/* Along one axis: how far two boxes may be apart, and whether they are no further apart than that. */
static struct r_a16_c boxes_meet(u32 middle, u32 other_middle, u32 half, u32 other_half)
{
    u16 at = rd16(middle);
    u16 apart = (u16)(at - rd16(other_middle));
    u16 reach;

    if ((apart & 0x8000) != 0) {
        apart = (u16)-apart;
    }
    wr16(remainder, apart);
    reach = rd16(half);
    reach = (u16)(reach + rd16(other_half));
    return (struct r_a16_c){ reach, reach >= rd16(remainder) };
}

/* Whether the guard box meets the striking box. A box without a size never does. */
static bool guard_meets(void)
{
    u16 width = rd16(guard_half_width);

    if ((width | rd16(guard_half_height)) == 0) {
        return false;
    }
    return boxes_meet(multiply_b, product_low, guard_half_width, product_word_2).c
        && boxes_meet(multiply_b_high, product_word_1, guard_half_height, product_word_3).c;
}

/* Sets the bit of number `from` in a byte of a record. */
static u8 mark(u32 place, u16 from)
{
    u8 bits = rd8(bit_of_number + from);

    bits |= rd8(place);
    wr8(place, bits);
    return bits;
}

/*
 * @routine C2:052E EnemyCheckStruck
 * WHAT IT DOES: Finds whether a character strikes the actor whose turn it is and notes it with both.
 * HOW: If the search finds a character, the actor's bit is set in $5A of the character and the character's
 * bit in $59 of the actor.
 * WAITS: no.
 * Entry: y, a leftover. Exit: the registers as they are left, x the actor's record.
 */
struct r_a8_x16_y16 EnemyCheckStruck(u16 y)
{
    struct r_a8_x16_y16_c found = EnemyFindStriker(y);
    u16 self, hero;
    u8 bits;

    if (!found.c) {
        return (struct r_a8_x16_y16){ found.a, found.x, found.y };
    }
    self = rd16(actor_now_number);
    hero = hero_record(rd16(strike_hero));
    (void)mark(actor_has_hit + hero, self);
    hero = rd16(strike_hero);
    self = rd16(actor_now);
    bits = mark(actor_hit_by + self, hero);
    return (struct r_a8_x16_y16){ bits, rd16(actor_now), self };
}

/*
 * @routine C2:055E EnemyFindStriker
 * WHAT IT DOES: Looks for a character whose blow lands on the actor whose turn it is.
 * HOW: Lays out the actor's body and guard, then for each of the three characters the striking box; passes on
 * to the next one if he does not strike, is on another plane, is stopped by the guard, or misses the
 * body. An original slip: the guard's routine wants the character's number and is given the difference of
 * the two heights, so it looks at the right record only when that is the same number.
 * WAITS: no.
 * Entry: y, a leftover. Exit: the actor's record, true if one was found, his number in $0224, and leftovers.
 */
struct r_a8_x16_y16_c EnemyFindStriker(u16 y)
{
    struct r_a8_y16_c ready = EnemyLayOutBody(rd16(actor_now), y);
    u16 number;

    y = ready.y;
    if (ready.c) {
        return (struct r_a8_x16_y16_c){ ready.a, rd16(actor_now), y, false };
    }
    wr16(strike_hero, 0);
    do {
        struct r_y16_c out = ActorLayOutHeroBlow(rd16(strike_hero));

        y = out.y;
        if (!out.c) {
            struct r_a16_y16_c apart = ActorHeroOutOfHeight();

            y = apart.y;
            out.c = apart.c;
            if (!out.c) {
                out = EnemyGuardStopsBlow(apart.a);
                y = out.y;
            }
        }
        if (!out.c) {
            struct r_a8_c body = ActorBlowMeetsBody();

            if (body.c) {
                return (struct r_a8_x16_y16_c){ body.a, rd16(actor_now), y, true };
            }
        }
        (void)inc16(strike_hero);
        number = rd16(strike_hero);
    } while (number < HEROES);
    return (struct r_a8_x16_y16_c){ LO(number), rd16(actor_now), y, false };
}

/*
 * @routine C2:058F EnemyCheckStrikes
 * WHAT IT DOES: Finds whether the actor whose turn it is strikes a character and notes it with both.
 * HOW: If the search finds a character, the actor's bit is set in $59 of the character and the character's
 * bit in $5A of the actor.
 * WAITS: no.
 * Entry: y, a leftover. Exit: a leftover, the actor's record if a character was struck.
 */
u16 EnemyCheckStrikes(u16 y)
{
    struct r_x16_y16_c found = EnemyFindStruckHero(y);
    u16 self, hero;

    if (!found.c) {
        return found.y;
    }
    self = rd16(actor_now_number);
    hero = hero_record(rd16(strike_hero));
    (void)mark(actor_hit_by + hero, self);
    hero = rd16(strike_hero);
    self = rd16(actor_now);
    (void)mark(actor_has_hit + self, hero);
    return self;
}

/*
 * @routine C2:05BF EnemyFindStruckHero
 * WHAT IT DOES: Looks for a character on whom the blow of the actor whose turn it is lands.
 * HOW: Lays out the actor's striking box, then for each of the three characters the body and the guard;
 * passes on to the next one if he is out of it, on another plane, guarded, or not reached.
 * WAITS: no.
 * Entry: y, a leftover. Exit: the actor's record, true if one was found, his number in $0224, and a leftover.
 */
struct r_x16_y16_c EnemyFindStruckHero(u16 y)
{
    struct r_y16_c out = EnemyLayOutBlow(rd16(actor_now), y);

    y = out.y;
    if (out.c) {
        return (struct r_x16_y16_c){ rd16(actor_now), y, false };
    }
    wr16(strike_hero, 0);
    do {
        out = ActorLayOutHeroBody(rd16(strike_hero));
        y = out.y;
        if (!out.c) {
            struct r_a16_y16_c apart = ActorHeroOutOfHeight();

            y = apart.y;
            if (!apart.c && !ActorBlowMeetsGuard() && ActorBlowMeetsBody().c) {
                return (struct r_x16_y16_c){ rd16(actor_now), y, true };
            }
        }
        (void)inc16(strike_hero);
    } while (rd16(strike_hero) < HEROES);
    return (struct r_x16_y16_c){ rd16(actor_now), y, false };
}

/*
 * @routine C2:05F8 ActorBlowMeetsBody
 * WHAT IT DOES: Tells whether the striking box and the body meet.
 * HOW: On each axis the distance of the middles may be as much as the two halves together. A body without a
 * size is never met.
 * WAITS: no.
 * Entry: nothing. Exit: true if they meet, and the low byte of the last sum.
 */
struct r_a8_c ActorBlowMeetsBody(void)
{
    u16 size = rd16(body_half_width);
    struct r_a16_c meet;

    size |= rd16(body_half_height);
    if (size == 0) {
        return (struct r_a8_c){ 0, false };
    }
    meet = boxes_meet(multiply_a, product_low, body_half_width, product_word_2);
    if (meet.c) {
        meet = boxes_meet(multiply_a_high, product_word_1, body_half_height, product_word_3);
    }
    return (struct r_a8_c){ LO(meet.a), meet.c };
}

/*
 * @routine C2:062D EnemyGuardStopsBlow
 * WHAT IT DOES: Tells whether an actor's guard stops the blow of a character, and lets it ring once.
 * HOW: If the actor's bit is already in $5A of the character's record the blow is over. If the guard meets
 * the striking box the bit is set and sound 0 played. The number that comes in is not the character's, see
 * the routine that calls this one; the record is worked out from it all the same.
 * WAITS: as the handing over of a sound does.
 * Entry: number, taken for the character's number. Exit: that record, and true if the blow does not count.
 */
struct r_y16_c EnemyGuardStopsBlow(u16 number)
{
    u16 hero = hero_record(number);
    u16 self = rd16(actor_now_number);
    u8 bit = rd8(bit_of_number + self);

    if ((bit & rd8(actor_has_hit + hero)) != 0) {
        return (struct r_y16_c){ hero, true };
    }
    if (!guard_meets()) {
        return (struct r_y16_c){ hero, false };
    }
    (void)mark(actor_has_hit + hero, self);
    SoundActorEffect(0, 0x0000);
    return (struct r_y16_c){ hero, true };
}

/*
 * @routine C2:0690 ActorBlowMeetsGuard
 * WHAT IT DOES: Tells whether the striking box and the guard meet.
 * HOW: As for the body. A guard without a size is never met.
 * WAITS: no.
 * Entry: nothing. Exit: true if they meet.
 */
bool ActorBlowMeetsGuard(void)
{
    return guard_meets();
}

/*
 * @routine C2:06C5 ActorHeroOutOfHeight
 * WHAT IT DOES: Tells whether an actor and a character are too far apart in height for a blow.
 * HOW: Their heights may differ by $80 at most. If one of the two is on plane 1 and the other on plane 2, by
 * the two low bits of $0B, the answer is turned round.
 * WAITS: no.
 * Entry: nothing; $0224 is the character's number. Exit: the difference, the character's record, true if they
 * are out of reach.
 */
struct r_a16_y16_c ActorHeroOutOfHeight(void)
{
    u16 self = rd16(actor_now);
    u16 hero = hero_record(rd16(strike_hero));
    u8 planes = rd8(actor_plane + hero);
    struct r_a16_c apart;

    planes |= rd8(actor_plane + self);
    apart = ActorHeightsApart();
    if ((planes & 0x03) == 0x03) {
        apart.c = !apart.c;
    }
    return (struct r_a16_y16_c){ apart.a, hero, apart.c };
}

/*
 * @routine C2:06EF ActorHeightsApart
 * WHAT IT DOES: The difference of the two heights noted for a blow.
 * HOW: Subtracts $0264, the striker's, from $0262, the other's, and drops the sign.
 * WAITS: no.
 * Entry: nothing. Exit: the difference, and true if it is above $80.
 */
struct r_a16_c ActorHeightsApart(void)
{
    u16 struck = rd16(strike_body_height);
    u16 apart = (u16)(struck - rd16(strike_height));

    if ((apart & 0x8000) != 0) {
        apart = (u16)-apart;
    }
    return (struct r_a16_c){ apart, apart > 0x0080 };
}

/*
 * @routine C2:06FE EnemyLayOutBody
 * WHAT IT DOES: Lays out the body and the guard of the actor whose turn it is.
 * HOW: Widens the signed bytes at $C8 and $CC to words and adds the actor's place; its height at $66 counts
 * half on the way down and is kept for the test of heights.
 * WAITS: no.
 * Entry: self, the actor's record; y, a leftover. Exit: true if neither box has a size, and leftovers.
 */
struct r_a8_y16_c EnemyLayOutBody(u16 self, u16 y)
{
    u16 size = rd16(actor_body_box + 2 + self);
    u16 now;

    size |= rd16(actor_guard_box + 2 + self);
    if (size == 0) {
        return (struct r_a8_y16_c){ 0, y, true };
    }
    note_enemy_place(self);
    wr16(strike_body_height, rd16(actor_altitude + self));
    spread_box(actor_body_box, self, multiply_a);
    now = rd16(actor_now);
    spread_box(actor_guard_box, now, multiply_b);
    place_box(multiply_a, multiply_a_high);
    place_box(multiply_b, multiply_b_high);
    return (struct r_a8_y16_c){ rd8(multiply_b_high), (u16)(now + 4), false };
}

/*
 * @routine C2:0779 EnemyLayOutBlow
 * WHAT IT DOES: Lays out the striking box of the actor whose turn it is.
 * HOW: As for the body; the box is at $C0 and the height is kept as the striker's.
 * WAITS: no.
 * Entry: self, the actor's record; y, a leftover. Exit: true if the box has no size, and a leftover.
 */
struct r_y16_c EnemyLayOutBlow(u16 self, u16 y)
{
    if (rd16(actor_strike_box + 2 + self) == 0) {
        return (struct r_y16_c){ y, true };
    }
    note_enemy_place(self);
    wr16(strike_height, rd16(actor_altitude + self));
    spread_box(actor_strike_box, self, product_low);
    place_box(product_low, product_word_1);
    return (struct r_y16_c){ (u16)(self + 4), false };
}

/*
 * @routine C2:07C7 ActorLayOutHeroBody
 * WHAT IT DOES: Lays out the body and the guard of a character an actor may strike.
 * HOW: Only a character with 1 in the first byte of his record counts, and only if his bit is not yet in $5A
 * of the actor. A character's height is a byte at $45 and is doubled to be on the scale of an actor's. That
 * read takes a word, so the byte at $46 comes along in the high byte.
 * WAITS: no.
 * Entry: number, the character's. Exit: true if he does not count, and a leftover.
 */
struct r_y16_c ActorLayOutHeroBody(u16 number)
{
    u16 hero = hero_record(number);
    u16 self;
    u8 bit;

    if ((rd16(actor_in_use + hero) & 0x00FF) != 0x0001) {
        return (struct r_y16_c){ hero, true };
    }
    bit = rd8(bit_of_number + rd16(strike_hero));
    self = rd16(actor_now);
    if ((bit & rd8(actor_has_hit + self)) != 0) {
        return (struct r_y16_c){ hero, true };
    }
    wr16(remainder, rd16(hero_x + hero));
    wr16(remainder_high, rd16(hero_y + hero));
    wr16(strike_body_height, (u16)(rd16(actor_height + hero) << 1));
    spread_box(actor_body_box, hero, multiply_a);
    spread_box(actor_guard_box, hero, multiply_b);
    place_box(multiply_a, multiply_a_high);
    place_box(multiply_b, multiply_b_high);
    return (struct r_y16_c){ (u16)(hero + 4), false };
}

/*
 * @routine C2:0855 ActorLayOutHeroBlow
 * WHAT IT DOES: Lays out the striking box of a character who may strike an actor.
 * HOW: Only a character with 1 in the first byte of his record counts, whose $5A has not the actor's bit yet
 * and whose box at $C0 has a size.
 * WAITS: no.
 * Entry: number, the character's. Exit: true if he does not count, and a leftover.
 */
struct r_y16_c ActorLayOutHeroBlow(u16 number)
{
    u16 hero = hero_record(number);
    u8 bit;

    if ((rd16(actor_in_use + hero) & 0x00FF) != 0x0001) {
        return (struct r_y16_c){ hero, true };
    }
    bit = rd8(bit_of_number + rd16(actor_now_number));
    if ((bit & rd8(actor_has_hit + hero)) != 0) {
        return (struct r_y16_c){ hero, true };
    }
    if (rd16(actor_strike_box + 2 + hero) == 0) {
        return (struct r_y16_c){ hero, true };
    }
    wr16(remainder, rd16(hero_x + hero));
    wr16(remainder_high, rd16(hero_y + hero));
    wr16(strike_height, (u16)(rd16(actor_height + hero) << 1));
    spread_box(actor_strike_box, hero, product_low);
    place_box(product_low, product_word_1);
    return (struct r_y16_c){ (u16)(hero + 4), false };
}
