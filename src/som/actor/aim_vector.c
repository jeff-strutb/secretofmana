/* The way from one place to another as a length and a step of length one.
 * Given are the place it starts from, across in $0295 and down in $0299, and the place it goes to, in
 * $029D and $02A1. The length comes out in $02AD; the step across in $02A5 and the step down in $02A9
 * have 16 bits of fraction, the whole number in the word above.
 */
#include "som.h"

/* One part of the step: the way along it divided by the whole length. */
static void step_part(u32 way, u32 fraction, u32 whole)
{
    wr16(multiply_a, 0);
    wr16(multiply_a_high, rd16(way));
    wr16(multiply_b_high, 0);
    wr16(multiply_b, rd16(aim_length));
    ActorDivideSignedLongs();
    wr16(fraction, rd16(product_low));
    wr16(whole, rd16(product_word_1));
}

/* A word times itself. */
static void square(u32 way, u32 low, u32 high)
{
    u16 length = rd16(way);

    wr16(multiply_a, length);
    wr16(multiply_b, length);
    ActorMultiplySignedWords();
    wr16(low, rd16(product_low));
    wr16(high, rd16(product_word_1));
}

/* One place less another. */
static void take_from(u32 there, u32 here)
{
    u16 place = rd16(there);

    wr16(there, (u16)(place - rd16(here)));
}

/*
 * @routine C2:2F61 ActorAimVector
 * WHAT IT DOES: Length of the way between two places and the step of one dot along it.
 * HOW: Divides both ways by the length. A way straight up or down is told apart first: its length needs no
 * root and its step is 1 or -1. For two equal places that gives length 0 and a step of 1 down.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing; $029D and $02A1 hold the way across and down.
 */
void ActorAimVector(void)
{
    take_from(actor_scratch_7, actor_scratch_3);
    take_from(actor_scratch_5, actor_scratch_1);
    if (rd16(actor_scratch_5) == 0) {
        wr16(aim_length, rd16(actor_scratch_7));
        if (rd16(aim_length) & 0x8000) {
            u16 zero = rd16(word_zero);

            wr16(aim_length, (u16)(zero - rd16(aim_length)));
        }
        wr16(aim_step_x_part, 0);
        wr16(aim_step_x, 0);
        if (rd16(actor_scratch_7) & 0x8000) {
            wr16(aim_step_y, 0xFFFF);
        } else {
            wr16(aim_step_y, 0x0001);
        }
        wr16(aim_step_y_part, 0);
        return;
    }
    ActorAimLength();
    step_part(actor_scratch_5, aim_step_x_part, aim_step_x);
    step_part(actor_scratch_7, aim_step_y_part, aim_step_y);
}

/*
 * @routine C2:2FCC ActorAimLength
 * WHAT IT DOES: Length of a way, from how far it goes across and down.
 * HOW: Root of the sum of the squares. The squares stand in $02A5 and $02AD for the time being.
 * WAITS: no.
 * Entry: nothing in registers; the ways in $029D and $02A1. Exit: nothing; the length is in $02AD.
 */
void ActorAimLength(void)
{
    bool carry = false;
    u16 sum, more;

    square(actor_scratch_7, aim_step_x_part, aim_step_x);
    square(actor_scratch_5, aim_length, aim_square_high);
    sum = rd16(aim_step_x_part);
    more = rd16(aim_length);
    wr16(aim_step_x_part, add16(sum, more, &carry));
    sum = rd16(aim_step_x);
    more = rd16(aim_square_high);
    wr16(aim_step_x, add16(sum, more, &carry));
    wr16(multiply_a, rd16(aim_step_x_part));
    wr16(multiply_a_high, rd16(aim_step_x));
    ActorSquareRoot();
    wr16(aim_length, rd16(multiply_b));
}
