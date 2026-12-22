/* Spell effects: how the spark of effect number 6 finds its way. Its record is described where
 * it is made. */
#include "som.h"

enum { RIGHT, DOWN, LEFT, UP, DIRECTION = 3, VERTICAL = 1 };
enum { STRIDE = 0x10 };

/* The compare as the original makes it: the sign of the difference, turned round by the
   overflow that is left from an earlier sum. */
static bool is_less(u16 value, u16 than, bool overflow)
{
    bool negative = ((u16)(value - than) & 0x8000) != 0;

    return negative != overflow;
}

/* One step more when the first step already leads 16 to 31 dots past the goal, one less when it
   ends as far before it. */
static void fit_steps(u16 spark, u16 reached, u16 goal, bool upward)
{
    bool above = reached >= goal;
    u16 distance = above ? (u16)(reached - goal) : (u16)(goal - reached);

    if (distance >= 2 * STRIDE || distance < STRIDE) {
        return;
    }
    if (above == upward) {
        inc16(spark_steps_left + spark);
    } else {
        dec16(spark_steps_left + spark);
    }
}

/*
 * @routine D3:FA1D EffectSparkTurn
 * WHAT IT DOES: Turns the spark a quarter, to the side its target is on.
 * HOW: From up or down it goes left or right, and the other way round. The old direction moves
 * to bits 2 and 3. Original bug: the test is made for a signed compare, which needs the
 * overflow flag, but CMP does not set it; the flag is still that of a sum in the calling routine.
 * It is clear there unless the spark's record lies across $7E:8000.
 * WAITS: no.
 * Entry: the record of the spark, the overflow flag. Exit: nothing.
 */
void EffectSparkTurn(u16 spark, bool overflow)
{
    u16 old = rd16(actor_script_flags + spark) & DIRECTION;
    u16 target, place, direction;

    if ((old & VERTICAL) != 0) {
        target = rd16(actor_order_pose + spark);
        place = rd16(actor_script_counters + spark);
        direction = is_less(target, place, overflow) ? LEFT : RIGHT;
    } else {
        target = rd16(actor_order + spark);
        place = rd16(actor_script_pos + spark);
        direction = is_less(target, place, overflow) ? UP : DOWN;
    }
    wr16(actor_script_flags + spark, (u16)(old << 2 | direction));
}

/*
 * @routine D3:FA6F EffectSparkSetSpeed
 * WHAT IT DOES: Sets speed and length of the spark's next straight run.
 * HOW: 16 dots a step in the new direction, for 2 to 5 steps by chance. One more if the first
 * step ends 16 to 31 dots past the target, one less if it ends 16 to 31 dots before it. The
 * original also works out the length in dots and does not use it.
 * WAITS: no.
 * Entry: A, not used; the record of the spark. Exit: nothing.
 */
void EffectSparkSetSpeed(u16 unused, u16 spark)
{
    enum { MOST_STEPS = 4, FEWEST_STEPS = 2 };
    u16 down = 0, across = 0;
    u16 reached, goal;

    (void)unused;
    wr16(spark_steps_left + spark, (u16)(EffectDoorRandomBelow(MOST_STEPS) + FEWEST_STEPS));
    switch (rd16(actor_script_flags + spark) & DIRECTION) {
    case RIGHT:
        across = STRIDE;
        break;
    case DOWN:
        down = STRIDE;
        break;
    case LEFT:
        across = (u16)-STRIDE;
        break;
    default:
        down = (u16)-STRIDE;
        break;
    }
    if (down != 0) {
        reached = (u16)(down + rd16(actor_script_pos + spark));
        goal = rd16(actor_order + spark);
        fit_steps(spark, reached, goal, down == STRIDE);
    } else {
        reached = (u16)(across + rd16(actor_script_counters + spark));
        goal = rd16(actor_order_pose + spark);
        fit_steps(spark, reached, goal, across == STRIDE);
    }
    wr16(actor_kept_line + spark, across);
    wr16(actor_kept_x + spark, down);
}

/*
 * @routine D3:FB3F EffectSparkLayPiece
 * WHAT IT DOES: Takes the next piece of the trail for the place the spark has reached, and turns
 * the spark when its straight run is over.
 * HOW: The 20 pieces are used in turn. The old and the new direction together choose one of 16
 * rows of six pictures at DC:FD5A, a bend or a straight; the piece goes through the row.
 * WAITS: no.
 * Entry: the record of the spark. Exit: the same record; the piece.
 */
struct r_x16_y16 EffectSparkLayPiece(u16 spark)
{
    enum { PIECES = 20, PIECE_SIZE = 16, TABLES = 0xF800, RUN_SHAPES = 0xFD5A, ROW = 6 };
    u16 direction = rd16(actor_script_flags + spark) & DIRECTION;
    u16 number = (u16)(rd16(actor_script_stack + spark) + 1);
    u16 offset, piece, turn;

    if (number >= PIECES) {
        number = 0;
    }
    wr16(actor_script_stack + spark, number);
    offset = (u16)(number * PIECE_SIZE);
    piece = (u16)(offset + spark);
    if (dec16(spark_steps_left + spark) == 0) {
        bool overflow = (~(offset ^ spark) & (offset ^ piece) & 0x8000) != 0;

        EffectSparkTurn(spark, overflow);
        turn = rd16(actor_script_flags + spark);
        wr16(record_head + 10 + piece, turn);
        EffectSparkSetSpeed(turn, spark);
    } else {
        turn = (u16)(direction << 2 | direction);
        wr16(record_head + 10 + piece, turn);
    }
    wr16(record_head + 6 + piece, (u16)(turn * ROW * 2 + RUN_SHAPES - TABLES));
    wr16(record_head + 12 + piece, ROW);
    return (struct r_x16_y16){ spark, piece };
}
