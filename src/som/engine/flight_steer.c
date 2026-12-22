/* The flight: turning, climbing and flying on by the pad, and the place in the world. */
#include "som.h"

/* Buttons at $43 (the pad's high byte). */
enum {
    HELD_RIGHT = 0x01,
    HELD_LEFT = 0x02,
    HELD_DOWN = 0x04,
    HELD_UP = 0x08
};

/* At $5E the speed is a divisor: the larger, the slower. */
enum { STANDING = 0xFF };

/*
 * @routine C0:83C8 FlightScrollGround
 * WHAT IT DOES: Works out the scroll of the ground from the place in the world.
 * HOW: The place, less half a screen, so that it stands in the middle at dot $80
 * and line $70. The scroll across of the frame before is kept at $3A.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightScrollGround(void)
{
    wr16(event_object, rd16(text_or_ground_scroll_x));
    wr16(text_or_ground_scroll_x, (u16)((rd16(world_x) & 0x3FF) - 0x80));
    wr16(text_or_ground_scroll_y, (u16)((rd16(world_y) & 0x3FF) - 0x70));
}

/* Turns the heading by some of its 1024 steps, and the horizon with it. */
static void turn_heading(bool right, u8 steps)
{
    if (right) {
        wr16(flight_heading, (u16)(rd16(flight_heading) - steps) & 0x3FF);
        wr8(scratch_b, steps);
        FlightTurnHorizon(0x20, steps);
        wr8(flight_turn, 0x01);
    } else {
        wr16(flight_heading, (u16)(rd16(flight_heading) + steps) & 0x3FF);
        FlightTurnHorizon(0x00, steps);
        wr8(flight_turn, 0x80);
    }
}

/*
 * @routine C0:83E7 FlightTurnByPad
 * WHAT IT DOES: Turns the flight with left and right, and lets the turn run out for a while
 * after the button is let go.
 * HOW: 4 steps of 1024 a frame, 2 while the flight goes backwards. The last
 * direction stays at $3C. After the button is let go a count in its upper
 * bits rises by 8 a frame; whenever it meets the bit at $3D that bit moves up
 * and the turn goes on by 2 steps, so the turns come further and further
 * apart until the bit falls out. Seen from above nothing runs out.
 * The way of the turn at $7A is $80 to the left, 1 to the right, 0 for none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightTurnByPad(void)
{
    u8 held = rd8(pads_held + 1) & (HELD_LEFT | HELD_RIGHT);
    if (held != 0) {
        wr8(flight_turn_last, held);
        u8 steps = rd8(flight_facing_or_shake_y) == HELD_DOWN ? 2 : 4;
        if (rd8(flight_turn_wait) == 0) {
            wr8(flight_turn_wait, 8);
        }
        turn_heading(held & HELD_RIGHT, steps);
        return;
    }
    wr8(flight_turn, 0);
    if (rd8(flight_turn_wait) == 0) {
        return;
    }
    u8 count = (u8)(rd8(flight_turn_last) + 8);
    wr8(flight_turn_last, count);
    if ((count & rd8(flight_turn_wait)) == 0) {
        return;
    }
    wr8(flight_turn_wait, (u8)(rd8(flight_turn_wait) << 1));
    if (rd8(flight_view) & 0x80) {
        return;
    }
    turn_heading(rd8(flight_turn_last) & HELD_RIGHT, 2);
}

/*
 * @routine C0:8598 FlightClimbOrSink
 * WHAT IT DOES: Makes the flight climb while A is held and sink while B is held, and glide on a
 * little afterwards. Low enough, it changes to the view from above; lower still, it lands.
 * HOW: The height at $F8 changes by 2 a frame, by 1 below $30. Below $20 it only
 * goes on in some of the frames, unless it climbs. The glide counts at $6A and $6B as the
 * run out of a turn does. A height of $E0 is too high: the climb turns into sinking at
 * once. Below $2B the slanted view fades to the one from above, and there
 * below $10 a landing is tried. Bit 4 of $9E remembers that this fade was
 * begun by sinking; climbing past $32 then makes up a press of R, which
 * brings the slanted view back.
 * WAITS: no.
 * Entry: a whose high byte only is handed on. Exit: nothing.
 */
void FlightClimbOrSink(u16 a)
{
    enum { RISES = 1, SINKS = 2, SUNK_HERE = 0x10 };

    u8 speed = 2;
    if (rd8(pads_held) & 0x80) {
        if (rd8(flight_height) < 0x30) {
            speed = 1;
        }
    } else {
        u8 low = rd8(flight_height);
        if (low < 0x30) {
            speed = 1;
        }
        if (low < 0x20) {
            u8 skipped = ((low >> 2 & 3) ^ 3) | 1;
            if (skipped & rd8(frame_counter)) {
                return;
            }
        }
    }

    bool rises;
    if (rd8(pads_held) & 0x80) {
        wr8(flight_climb_wait, 4);
        wr8(flight_climb_last, RISES);
        rises = true;
    } else if (rd8(pads_held + 1) & 0x80) {
        wr8(flight_climb_wait, 4);
        wr8(flight_climb_last, SINKS);
        rises = false;
    } else {
        if (rd8(flight_climb_wait) == 0) {
            return;
        }
        u8 count = (u8)(rd8(flight_climb_last) + 4);
        wr8(flight_climb_last, count);
        if ((count & rd8(flight_climb_wait)) == 0) {
            return;
        }
        wr8(flight_climb_wait, (u8)(rd8(flight_climb_wait) << 1));
        speed--;
        rises = rd8(flight_climb_last) & RISES;
    }

    if (rises) {
        u8 height = (u8)(speed + rd8(flight_height));
        wr8(flight_height, height);
        if (height < 0x32) {
            return;
        }
        if (height < 0xE0) {
            u8 marks = rd8(layer_1_corner_x);
            wr8(layer_1_corner_x, (u8)(marks & ~SUNK_HERE));
            if (marks & SUNK_HERE) {
                set8(pads_pressed, 0x10);
            }
            return;
        }
        wr8(flight_climb_wait, 4);
        wr8(flight_climb_last, SINKS);
    }

    u8 height = (u8)(rd8(flight_height) - speed);
    if (height < 0x2B) {
        if (!(rd8(flight_view) & 0x80)) {
            if (!(rd8(flight_view) & 3)) {
                set8(layer_1_corner_x, SUNK_HERE);
                FlightDarkenView();
            }
            return;
        }
        if (height < 0x10) {
            FlightTryToLand(a);
            return;
        }
    }
    wr8(flight_height, height);
}

/*
 * @routine C0:8638 FlightMove
 * WHAT IT DOES: Moves the flight over the world, forwards or backwards.
 * HOW: Works out the speed, then adds or takes off its two parts.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightMove(void)
{
    FlightSetSpeed();
    if (rd8(flight_facing_or_shake_y) & HELD_DOWN) {
        FlightMoveBackwards(0, 0);
    } else {
        FlightMoveForwards(0, 0);
    }
}

/*
 * @routine C0:8648 FlightMoveBackwards
 * WHAT IT DOES: Adds the speed's two parts to the place in the world.
 * HOW: Down ($68 to $FC) before across ($66 to $FA).
 * WAITS: no.
 * Entry: x and y the ways the ground is said to go when it does not move. Exit:
 * nothing.
 */
void FlightMoveBackwards(u8 x, u8 y)
{
    u16 place = rd16(world_y);
    wr16(world_y, (u16)(place + rd16(flight_step_y)));
    place = rd16(world_x);
    wr16(world_x, (u16)(place + rd16(flight_step_x)));
    FlightNoteNewTiles(x, y);
}

/*
 * @routine C0:8658 FlightMoveForwards
 * WHAT IT DOES: Takes the speed's two parts off the place in the world.
 * HOW: Down before across.
 * WAITS: no.
 * Entry: x and y the ways the ground is said to go when it does not move. Exit:
 * nothing.
 */
void FlightMoveForwards(u8 x, u8 y)
{
    u16 place = rd16(world_y);
    wr16(world_y, (u16)(place - rd16(flight_step_y)));
    place = rd16(world_x);
    wr16(world_x, (u16)(place - rd16(flight_step_x)));
    FlightNoteNewTiles(x, y);
}

/*
 * Whether another column or row of tiles is reached: 1 on, 2 back, or what was
 * given. The new one is noted. Only the sign of the difference and a new place of 0
 * are looked at, so the wrap of the world comes out right.
 */
static u8 tiles_passed(u32 place, u32 noted, u8 none)
{
    u16 now = rd16(place) & 0xFFF8;
    u16 before = rd16(noted);
    if (now == before) {
        return none;
    }
    wr16(noted, now);
    if ((u16)(now - before) & 0x8000) {
        return 2;
    }
    return now >= before || now == 0 ? 1 : 2;
}

/*
 * @routine C0:8666 FlightNoteNewTiles
 * WHAT IT DOES: Notes which way new columns and rows of the world map must be fetched.
 * HOW: Compares the place in steps of 8 dots with that of the last time, at $70
 * and $72. The ways, 1 on and 2 back, go to $2F across and $2E down.
 * WAITS: no.
 * Entry: x and y what is noted across and down when nothing new is needed.
 * Exit: nothing.
 */
void FlightNoteNewTiles(u8 x, u8 y)
{
    u8 across = tiles_passed(world_x, flight_tile_x, x);
    u8 down = tiles_passed(world_y, flight_tile_y, y);
    wr8(map_columns_wanted, across);
    wr8(map_rows_wanted, down);
}

/*
 * @routine C0:869B FlightSetSpeed
 * WHAT IT DOES: Makes the flight faster while up or down is held and slower when it is let go.
 * HOW: The divisor at $5E goes down by 3 a frame to the best for the direction ($5C
 * forwards, $5D backwards), and up by 4 a frame to $FF, where the flight
 * stands. With the other direction held it brakes by 8 a frame and the
 * direction at $5F changes only when it stands; the flyer's parts then go
 * to other places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightSetSpeed(void)
{
    u8 held = rd8(pads_held + 1) & (HELD_UP | HELD_DOWN);
    if (held == 0) {
        u8 slower = rd8(flight_slowness_or_shake_x);
        if (slower != STANDING) {
            if (slower < 0x100 - 4) {
                wr8(flight_slowness_or_shake_x, (u8)(slower + 4));
                FlightSplitSpeed();
                return;
            }
            wr8(flight_slowness_or_shake_x, STANDING);
        }
        wr8(flight_step_x, 0);
        wr8(flight_step_x + 1, 0);
        wr8(flight_step_y, 0);
        wr8(flight_step_y + 1, 0);
        return;
    }

    if (held != rd8(flight_facing_or_shake_y)) {
        if (rd8(flight_slowness_or_shake_x) != STANDING) {
            u8 slower = rd8(flight_slowness_or_shake_x);
            wr8(flight_slowness_or_shake_x, slower < 0x100 - 8 ? (u8)(slower + 8) : STANDING);
            FlightSplitSpeed();
            return;
        }
        wr8(flight_facing_or_shake_y, held);
        FlightAimParts();
    }

    u8 best = rd8(flight_best_backwards);
    if (!(held & HELD_DOWN)) {
        best = rd8(boss_flags);
    }
    wr8(scratch_a, best);
    u8 now = rd8(flight_slowness_or_shake_x);
    if (now != rd8(scratch_a)) {
        u8 faster = (u8)(rd8(flight_slowness_or_shake_x) - 3);
        if (faster < rd8(scratch_a)) {
            faster = rd8(scratch_a);
        }
        wr8(flight_slowness_or_shake_x, faster);
    }
    FlightSplitSpeed();
}

/*
 * @routine C0:8700 FlightSplitSpeed
 * WHAT IT DOES: Works out how far the flight goes in this frame, across and down.
 * HOW: The heading's sines at $30 and $32 are divided by the divisor at $5E. What
 * is left over goes into the next frame's division, at $62 and $64, so nothing
 * is lost. The quarter of the circle, bits 8 and 9 of the heading, gives the
 * signs. The step down is read from the divider as one byte only.
 * WAITS: no.
 * Entry: nothing. Exit: the steps at $66 across and $68 down.
 */
void FlightSplitSpeed(void)
{
    u16 sum = rd16(flight_step_rest_y);
    wr16(WRDIVL, (u16)(sum + rd16(flight_cosine)));
    wr8(WRDIVB, rd8(flight_slowness_or_shake_x));
    sum = rd16(flight_step_rest_x);
    sum = (u16)(sum + rd16(flight_sine));
    u16 down = rd8(RDDIVL);
    wr16(flight_step_rest_y, rd16(RDMPYL));
    wr16(WRDIVL, sum);
    wr8(WRDIVB, rd8(flight_slowness_or_shake_x));
    u16 across = rd16(RDDIVL);
    wr16(flight_step_rest_x, rd16(RDMPYL));

    bool second_half = rd16(flight_heading) & 0x200;
    bool odd_quarter = rd16(flight_heading) & 0x100;
    wr16(flight_step_y, second_half == odd_quarter ? down : (u16)-down);
    wr16(flight_step_x, second_half ? (u16)-across : across);
}
