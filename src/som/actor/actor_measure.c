/* Questions an actor's routine asks: was it struck, how far and where is a character, how is he. */
#include "som.h"

/* The record of character or enemy `number`, of which the low byte counts. */
static u16 record_of(u8 number)
{
    return (u16)((number << 9) + 0xE000);
}

/* A difference without its sign. */
static u16 without_sign(u16 difference)
{
    return (difference & 0x8000) != 0 ? (u16)-difference : difference;
}

/* Puts the place of someone and that of the running actor where the direction routines want them. */
static u16 set_places(u8 number)
{
    u16 other = record_of(number);
    u16 self;

    wr16(multiply_a, rd16(hero_x + other));
    wr16(multiply_b, rd16(hero_y + other));
    self = rd16(actor_now);
    wr16(product_low, rd16(actor_map_x + self));
    wr16(remainder, rd16(actor_map_y + self));
    return self;
}

/* Divides the full hit points of a record by those left; the answer is in $0256. Hands back the record if
   nothing is left, for then the division returns at once, and else what the division leaves. */
static u16 divide_hit_points(u16 record)
{
    u16 left = rd16(actor_hit_points + record);
    u16 rest;

    wr16(multiply_b, left);
    wr16(multiply_a, rd16(actor_hit_points_full + record));
    rest = ActorDivideWords(LO(record)).x;
    return left == 0 ? record : rest;
}

/*
 * @routine C2:0501 ActorWasStruck
 * WHAT IT DOES: Tells whether an actor was struck since it was last asked, or has fallen.
 * HOW: The top bit of $0191 is the one for having fallen; it leaves the mark alone. The mark is bit 0 of $34
 * and is cleared.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true if so.
 */
bool ActorWasStruck(u16 self)
{
    u8 marks;

    if ((rd8(actor_conditions + 1 + self) & 0x80) != 0) {
        return true;
    }
    marks = rd8(actor_struck_marks + self);
    if ((marks & 0x01) == 0) {
        return false;
    }
    wr8(actor_struck_marks + self, marks & 0xFE);
    return true;
}

/*
 * @routine C2:051C ActorTakeSecondMark
 * WHAT IT DOES: Tells whether the byte at $35 of an actor's record is set, and clears it.
 * HOW: It is only written if it was not 0.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true if it was set.
 */
bool ActorTakeSecondMark(u16 self)
{
    if (rd8(actor_second_mark + self) == 0) {
        return false;
    }
    wr8(actor_second_mark + self, 0);
    return true;
}

/*
 * @routine C2:08BC ActorNearnessOfHero
 * WHAT IT DOES: How near a character is to the running actor, from 0 near to 4 far.
 * HOW: The distance in steps of 16 dots less one, kept between 0 and 4.
 * WAITS: no.
 * Entry: number, the character's. Exit: the step and the actor's record; $0299 is the distance.
 */
struct r_a16_x16 ActorNearnessOfHero(u8 number)
{
    struct r_a16_x16 far = ActorDistanceToHero(number);
    u16 steps;

    wr16(actor_scratch_3, far.a);
    steps = far.a >> 4;
    if (steps == 0) {
        far.a = 0;
    } else {
        far.a = steps - 1 < 4 ? (u16)(steps - 1) : 4;
    }
    return far;
}

/*
 * @routine C2:08D9 ActorDistanceSteps
 * WHAT IT DOES: The distance from the running actor to a character in steps of 16 dots.
 * HOW: Across and down added up, divided by 16.
 * WAITS: no.
 * Entry: number, the character's. Exit: the steps and the actor's record; $0299 is the distance.
 */
struct r_a16_x16 ActorDistanceSteps(u8 number)
{
    struct r_a16_x16 far = ActorDistanceToHero(number);

    wr16(actor_scratch_3, far.a);
    far.a >>= 4;
    return far;
}

/*
 * @routine C2:08E3 ActorDistanceToHero
 * WHAT IT DOES: The distance from the running actor to a character.
 * HOW: Works out the record from the number and measures to that.
 * WAITS: no.
 * Entry: number, the character's. Exit: the distance and the actor's record.
 */
struct r_a16_x16 ActorDistanceToHero(u8 number)
{
    return ActorDistanceToRecord(record_of(number));
}

/*
 * @routine C2:08F1 ActorDistanceToRecord
 * WHAT IT DOES: The distance from the running actor to someone, across and down added up.
 * HOW: The two parts stay in $0295 and $0297.
 * WAITS: no.
 * Entry: other, the record of a character. Exit: the distance and the actor's record.
 */
struct r_a16_x16 ActorDistanceToRecord(u16 other)
{
    u16 self, across, down;

    wr16(actor_scratch_1, rd16(hero_x + other));
    wr16(actor_scratch_2, rd16(hero_y + other));
    self = rd16(actor_now);
    across = rd16(actor_map_x + self);
    across = without_sign((u16)(across - rd16(actor_scratch_1)));
    wr16(actor_scratch_1, across);
    down = rd16(actor_map_y + self);
    down = without_sign((u16)(down - rd16(actor_scratch_2)));
    wr16(actor_scratch_2, down);
    return (struct r_a16_x16){ (u16)(down + rd16(actor_scratch_1)), self };
}

/*
 * @routine C2:091D ActorHeroDirection4
 * WHAT IT DOES: In which of 4 directions a character is seen from the running actor.
 * HOW: Hands both places to the routine that works the direction out.
 * WAITS: no.
 * Entry: number, the character's. Exit: the direction and the actor's record.
 */
struct r_a16_x16 ActorHeroDirection4(u8 number)
{
    u16 self = set_places(number);

    return (struct r_a16_x16){ ActorDirectionOf4(), self };
}

/*
 * @routine C2:0941 ActorHeroDirection8
 * WHAT IT DOES: In which of 8 directions a character is seen from the running actor.
 * HOW: Hands both places to the routine that works the direction out.
 * WAITS: no.
 * Entry: number, the character's. Exit: the direction and the actor's record.
 */
struct r_a16_x16 ActorHeroDirection8(u8 number)
{
    u16 self = set_places(number);

    return (struct r_a16_x16){ ActorDirectionOf8(), self };
}

/*
 * @routine C2:0965 ActorHeroDirection256
 * WHAT IT DOES: In which of 256 directions a character is seen from the running actor.
 * HOW: Hands both places to the routine that works the direction out.
 * WAITS: no.
 * Entry: number, the character's. Exit: the direction.
 */
u16 ActorHeroDirection256(u8 number)
{
    (void)set_places(number);
    return ActorDirectionOf256();
}

/*
 * @routine C2:0989 ActorHeroLossUnused
 * WHAT IT DOES: How badly off a character is: 0 to 4 for how many times half his full hit points hold what he
 * has left. Nothing calls it.
 * HOW: 0 for one who has fallen; else the division's answer, halved, 4 at most. As nobody takes the answer
 * the C keeps only what the routine leaves in memory.
 * WAITS: no.
 * Entry: number, the character's. Exit: nothing anybody uses.
 */
void ActorHeroLossUnused(u8 number)
{
    u16 record = record_of(number);

    if ((rd16(actor_conditions + record) & 0x8000) != 0) {
        (void)rd16(word_zero);
        return;
    }
    (void)divide_hit_points(record);
    (void)rd16(product_low);
}

/*
 * @routine C2:09B4 ActorOwnLoss
 * WHAT IT DOES: How badly off the running actor is: 1 while it has more than half, up to 4; 0 if
 * it has fallen.
 * HOW: How many times its full hit points hold what it has left, 4 at most. With none left the division does
 * nothing and what was in $0256 before counts.
 * WAITS: no.
 * Entry: nothing. Exit: the number, and a leftover: the actor's record if it has fallen or has no hit points.
 */
struct r_a16_x16 ActorOwnLoss(void)
{
    u16 self = rd16(actor_now);
    u16 times, rest;

    if ((rd16(actor_conditions + self) & 0x8000) != 0) {
        return (struct r_a16_x16){ rd16(word_zero), self };
    }
    rest = divide_hit_points(self);
    times = rd16(product_low);
    return (struct r_a16_x16){ times < 4 ? times : 4, rest };
}

/*
 * @routine C2:09D6 ActorHeroConditionUnused
 * WHAT IT DOES: Which group of conditions a character is under, out of those asked for. Nothing calls it.
 * HOW: The groups in their order are the bits $8000 (0), $0200 (1), $007F (2), $0180 (3), $1C00 (4) and
 * $6000 (5); $FFFF for none. As nobody takes the answer the C keeps only what the routine leaves in
 * memory: the bits asked for in $0295, narrowed to those the character has if he has any at all.
 * WAITS: no.
 * Entry: number, the character's; wanted, the conditions asked for. Exit: nothing anybody uses.
 */
void ActorHeroConditionUnused(u8 number, u16 wanted)
{
    u16 conditions;

    wr16(actor_scratch_1, wanted);
    conditions = rd16(actor_conditions + record_of(number));
    if (conditions != 0) {
        wr16(actor_scratch_1, conditions & rd16(actor_scratch_1));
    }
}

/*
 * @routine C2:0A25 ActorHeroChargeUnused
 * WHAT IT DOES: 0 if the byte at $019B of a character's record is set, $FFFF if not. Nothing calls it.
 * HOW: Only reads, and nobody takes the answer, so nothing is left of it.
 * WAITS: no.
 * Entry: number, the character's. Exit: nothing anybody uses.
 */
void ActorHeroChargeUnused(u8 number)
{
    (void)rd16(actor_strike_charge + record_of(number));
}
