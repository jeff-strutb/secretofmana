/* The direction from one place to another, in 4, 8 or 256 parts of a turn.
 * Given are the place looked at, across in $0246 and down in $024E, and the place it is seen from, in
 * $0256 and $025E. Directions begin with 0 to the right and go on by way of down, left and up.
 * $026A is the quarter of the turn, $026C the part within it.
 */
#include "som.h"

enum { MOST_STEPS = 0x1F, QUARTER_LAST = 0x3F, FULL_TURN = 0x100 };

/* A word becomes positive. */
static void make_positive(u32 place)
{
    if (rd16(place) & 0x8000) {
        u16 zero = rd16(word_zero);

        wr16(place, (u16)(zero - rd16(place)));
    }
}

/* The part of the quarter counted from its other end. */
static void count_from_other_end(u16 last)
{
    wr16(picture_scratch_3, (u16)(last - rd16(picture_scratch_3)));
}

/* What all three have in common: the way there, its quarter, and its length each way. */
static void find_quarter(void)
{
    ActorDirectionWay();
    ActorDirectionQuarter();
    ActorDirectionLengths();
}

/*
 * @routine C2:2E2A ActorDirectionOf4
 * WHAT IT DOES: Direction to a place, one of four.
 * HOW: The quarter, plus one if the way is nearer to the quarter's far edge.
 * WAITS: no.
 * Entry: nothing in registers. Exit: 0 right, 1 down, 2 left, 3 up.
 */
u16 ActorDirectionOf4(void)
{
    u16 direction;

    find_quarter();
    ActorDirectionPartOf2();
    if ((rd16(picture_scratch_2) & 1) == 0) {
        count_from_other_end(1);
    }
    direction = rd16(picture_scratch_2);
    direction = (u16)(direction + rd16(picture_scratch_3));
    if (direction == 4) {
        direction = rd16(word_zero);
    }
    return direction;
}

/*
 * @routine C2:2E50 ActorDirectionOf8
 * WHAT IT DOES: Direction to a place, one of eight.
 * HOW: Twice the quarter, plus 0 to 2 for near its first edge, in its middle or near its far edge.
 * WAITS: no.
 * Entry: nothing in registers. Exit: 0 right, 2 down, 4 left, 6 up, and the odd ones between them.
 */
u16 ActorDirectionOf8(void)
{
    u16 direction;

    find_quarter();
    ActorDirectionPartOf3();
    if ((rd16(picture_scratch_2) & 1) == 0) {
        count_from_other_end(2);
    }
    direction = (u16)(rd16(picture_scratch_2) << 1);
    direction = (u16)(direction + rd16(picture_scratch_3));
    if (direction == 8) {
        direction = rd16(word_zero);
    }
    return direction;
}

/*
 * @routine C2:2E77 ActorDirectionOf256
 * WHAT IT DOES: Direction to a place, one of 256.
 * HOW: 64 times the quarter, plus the part from ActorDirectionPartOf64.
 * WAITS: no.
 * Entry: nothing in registers. Exit: $00 right, $40 down, $80 left, $C0 up.
 */
u16 ActorDirectionOf256(void)
{
    u16 direction;

    find_quarter();
    ActorDirectionPartOf64();
    if ((rd16(picture_scratch_2) & 1) != 0) {
        count_from_other_end(QUARTER_LAST);
    }
    direction = rd16(picture_scratch_2);
    direction = (u16)(direction << 8 | direction >> 8) >> 2;
    direction = (u16)(direction + rd16(picture_scratch_3));
    if (direction >= FULL_TURN) {
        direction = rd16(word_zero);
    }
    return direction;
}

/*
 * @routine C2:2EA0 ActorDirectionWay
 * WHAT IT DOES: The way from the place seen from to the place looked at.
 * HOW: Takes one from the other, across and down.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorDirectionWay(void)
{
    u16 there = rd16(multiply_a);

    wr16(multiply_a, (u16)(there - rd16(product_low)));
    there = rd16(multiply_b);
    wr16(multiply_b, (u16)(there - rd16(remainder)));
}

/*
 * @routine C2:2EAF ActorDirectionQuarter
 * WHAT IT DOES: Which quarter of the turn the way lies in.
 * HOW: 0 right and down, 1 left and down, 2 left and up, 3 right and up; counted from the two signs, with
 * the last two changed over so that the quarters follow each other round.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorDirectionQuarter(void)
{
    u16 quarter;

    wr16(picture_scratch_2, 0);
    if (rd16(multiply_b) & 0x8000) {
        inc16(picture_scratch_2);
        inc16(picture_scratch_2);
    }
    if (rd16(multiply_a) & 0x8000) {
        inc16(picture_scratch_2);
    }
    quarter = rd16(picture_scratch_2);
    if (quarter >= 2) {
        wr16(picture_scratch_2, quarter ^ 1);
    }
}

/*
 * @routine C2:2ECC ActorDirectionLengths
 * WHAT IT DOES: Takes the signs off the way across and the way down.
 * HOW: 0 less the number, where it is negative.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorDirectionLengths(void)
{
    make_positive(multiply_a);
    make_positive(multiply_b);
}

/*
 * @routine C2:2EE3 ActorDirectionPartOf2
 * WHAT IT DOES: Whether the way goes more down than across.
 * HOW: 0 in $026C when it does or is even, 1 when it goes more across.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorDirectionPartOf2(void)
{
    u16 down = rd16(multiply_b);

    if (down >= rd16(multiply_a)) {
        wr16(picture_scratch_3, 0);
    } else {
        wr16(picture_scratch_3, 1);
    }
}

/*
 * @routine C2:2EF4 ActorDirectionPartOf3
 * WHAT IT DOES: Whether the way goes mostly down, mostly across, or slantwise.
 * HOW: 0 in $026C when it goes down at least twice as far as across, 2 when it goes across at least
 * twice as far as down, else 1. The halves are made in $025E and $0256.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorDirectionPartOf3(void)
{
    u16 half;

    wr16(picture_scratch_3, 2);
    wr16(remainder, rd16(multiply_b));
    wr16(remainder, rd16(remainder) >> 1);
    half = rd16(remainder);
    if (half >= rd16(multiply_a)) {
        wr16(picture_scratch_3, 0);
        return;
    }
    wr16(product_low, rd16(multiply_a));
    wr16(product_low, rd16(product_low) >> 1);
    half = rd16(product_low);
    if (half < rd16(multiply_b)) {
        dec16(picture_scratch_3);
    }
}

/*
 * @routine C2:2F1A ActorDirectionPartOf64
 * WHAT IT DOES: How steep the way is, from 0 for flat to 62 for straight down.
 * HOW: Divides the longer way by the shorter, 31 at most, and takes that from 31 when the way is flat or
 * adds it when it is steep: coarse near the slant, fine near the edges. For two equal places the division
 * by 0 leaves $0256 as it was, so the part comes from the place seen from.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void ActorDirectionPartOf64(void)
{
    u16 across, times, part;

    wr16(picture_scratch_3, MOST_STEPS);
    across = rd16(multiply_a);
    if (across >= rd16(multiply_b)) {
        (void)ActorDivideWords(0);
        times = rd16(product_low);
        if (times > MOST_STEPS) {
            times = MOST_STEPS;
        }
        wr16(product_low, times);
        part = rd16(picture_scratch_3);
        wr16(picture_scratch_3, (u16)(part - rd16(product_low)));
        return;
    }
    across = rd16(multiply_a);
    if (across == 0) {
        times = MOST_STEPS;
    } else {
        wr16(product_low, across);
        wr16(multiply_a, rd16(multiply_b));
        wr16(multiply_b, rd16(product_low));
        (void)ActorDivideWords(0);
        times = rd16(product_low);
        if (times > MOST_STEPS) {
            times = MOST_STEPS;
        }
    }
    wr16(product_low, times);
    part = rd16(picture_scratch_3);
    wr16(picture_scratch_3, (u16)(part + rd16(product_low)));
}
