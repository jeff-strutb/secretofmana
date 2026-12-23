/* The flight: turning, climbing and flying on by the pad, and the place in the world. */
#include "engine/flight_parts.h"

#include <stdlib.h>

#include "engine/flight_horizon.h"

/* Turns the heading by some of its 1024 steps, and the horizon with it. */
static void turn_heading(FlightTurn turn, int steps)
{
    enum { CIRCLE = 1024 };

    g.flight_heading = (u16)((g.flight_heading + (turn == TURN_RIGHT ? CIRCLE - steps : steps)) % CIRCLE);
    FlightTurnHorizon(turn == TURN_RIGHT, steps);
    flight.turn = turn;
}

u16 FlightTurnHeld(void)
{
    const u16 held = g.pads_held[0];
    bool left = held & BUTTON_LEFT, right = held & BUTTON_RIGHT;

    if (plus(PLUS_ENHANCED_WORLD_MAP)) {        /* the shoulders turn too */
        left |= (held & BUTTON_L) != 0;
        right |= (held & BUTTON_R) != 0;
        if (left && right)
            return 0;
    }
    return right ? BUTTON_RIGHT : left ? BUTTON_LEFT : 0;
}

u16 FlightGoHeld(void)
{
    const u16 held = g.pads_held[0] & (BUTTON_UP | BUTTON_DOWN);

    if (held == 0 && plus(PLUS_ENHANCED_WORLD_MAP) && g.pads_held[0] & BUTTON_A)        /* on, whichever way it goes */
        return flight.from_front ? BUTTON_DOWN : BUTTON_UP;
    return held;
}

/* A rises, or X in a "New Game +", where A flies; B sinks. */
static FlightClimb climb_held(void)
{
    const u16 held = g.pads_held[0];

    if (plus(PLUS_ENHANCED_WORLD_MAP)) {
        if (held & BUTTON_X)
            return held & BUTTON_B ? CLIMB_NONE : CLIMB_RISES;
    } else if (held & BUTTON_A) {
        return CLIMB_RISES;
    }
    return held & BUTTON_B ? CLIMB_SINKS : CLIMB_NONE;
}

/*
 * @routine C0:83E7 FlightTurnByPad
 * WHAT IT DOES: Turns the flight with left and right, and lets the turn run out for a while after the button is let
 * go. Seen from above nothing runs out.
 * HOW: 4 steps a frame, 2 while the flight goes backwards, but in a "New Game +". After the button is let go the turn goes on by 2 steps
 * now and then, further and further apart, until the bit to wait for falls out.
 */
void FlightTurnByPad(void)
{
    enum { STEPS = 4, STEPS_SLOW = 2, WAIT_FIRST = 1, WAIT_LAST = 16 };

    u16 held = FlightTurnHeld();
    if (held != 0) {
        flight.turn_way = held & BUTTON_RIGHT ? TURN_RIGHT : TURN_LEFT;
        flight.turn_count = 0;
        if (flight.turn_wait == 0)
            flight.turn_wait = WAIT_FIRST;
        turn_heading(flight.turn_way, flight.from_front && !plus(PLUS_ENHANCED_WORLD_MAP) ? STEPS_SLOW : STEPS);
        return;
    }
    flight.turn = TURN_NONE;
    if (flight.turn_wait == 0)
        return;
    flight.turn_count++;
    if (!(flight.turn_count & flight.turn_wait))
        return;
    flight.turn_wait = flight.turn_wait == WAIT_LAST ? 0 : (u8)(flight.turn_wait << 1);
    if (!g.flight_from_above)
        turn_heading(flight.turn_way, STEPS_SLOW);
}

/* What the pad asks for, or what still runs out: the way, and by how much less than usual. */
static FlightClimb climb_wanted(int *speed)
{
    enum { WAIT_FIRST = 1, WAIT_LAST = 32 };

    const FlightClimb held = climb_held();
    if (held != CLIMB_NONE) {
        flight.climb_way = held;
        flight.climb_count = 0;
        flight.climb_wait = WAIT_FIRST;
        return flight.climb_way;
    }
    if (flight.climb_wait == 0)
        return CLIMB_NONE;
    flight.climb_count++;
    if (!(flight.climb_count & flight.climb_wait))
        return CLIMB_NONE;
    flight.climb_wait = flight.climb_wait == WAIT_LAST ? 0 : (u8)(flight.climb_wait << 1);
    --*speed;
    return flight.climb_way;
}

/* The original counts climbing out of the view from above as a press of R, which takes the player into it when he has changed the view
   himself in between. In a "New Game +" it only ever leaves it. */
static void rise_out_of_above(void)
{
    if (g.flight_fade != VIEW_STAYS)
        return;
    if (g.flight_from_above)
        FlightDarkenView();
    flight.sunk_to_above = false;
}

/*
 * @routine C0:8598 FlightClimbOrSink
 * WHAT IT DOES: Makes the flight climb while A is held and sink while B is held, and glide on a little afterwards. Low
 * enough, it changes to the view from above; lower still, it lands.
 * HOW: The height changes by 2 a frame, by 1 below $30. Below $20 it only goes on in some of the frames, unless it
 * climbs. The glide runs out as a turn does. A height of $E0 is too high: the climb turns into sinking at once. Below
 * $2B the slanted view changes to the one from above, and there below $10 a landing is tried. When sinking has brought
 * that change, climbing past $32 counts as a press of R, which brings the slanted view back.
 */
void FlightClimbOrSink(void)
{
    enum { SLOW_BELOW = 0x30, SKIPS_BELOW = 0x20, SLANTED_FROM = 0x32, TOO_HIGH = 0xE0, ABOVE_BELOW = 0x2B, LANDS_BELOW = 0x10 };

    int speed = g.flight_height < SLOW_BELOW ? 1 : 2;
    if (climb_held() != CLIMB_RISES && g.flight_height < SKIPS_BELOW) {
        int skipped = (3 - (g.flight_height >> 2 & 3)) | 1;
        if (skipped & g.frame_counter)
            return;
    }

    FlightClimb way = climb_wanted(&speed);
    if (way == CLIMB_NONE)
        return;

    if (way == CLIMB_RISES) {
        g.flight_height += speed;
        if (g.flight_height < SLANTED_FROM)
            return;
        if (g.flight_height < TOO_HIGH) {
            if (plus(PLUS_ENHANCED_WORLD_MAP) && flight.sunk_to_above) {
                rise_out_of_above();
                return;
            }
            if (flight.sunk_to_above)
                FlightPressView();
            flight.sunk_to_above = false;
            return;
        }
        flight.climb_wait = 1;
        flight.climb_way = CLIMB_SINKS;
        flight.climb_count = 0;
    }

    int height = g.flight_height - speed;
    if (height < ABOVE_BELOW && !g.flight_from_above) {
        if (g.flight_fade == VIEW_STAYS) {
            flight.sunk_to_above = true;
            FlightDarkenView();
        }
        return;
    }
    if (height < LANDS_BELOW) {
        FlightTryToLand();
        return;
    }
    g.flight_height = (u8)height;
}

/* Which row or column of tiles comes in reach: only the sign of the difference and a new place of 0 are looked at, so
   the wrap of the numbers comes out right. The new place is noted. */
static FieldEdge tiles_passed(u16 place, u16 *noted)
{
    enum { DOTS_IN_TILE = 7 };

    u16 now = (u16)(place & ~DOTS_IN_TILE);
    u16 before = *noted;
    *noted = now;
    if (now == before)
        return NO_EDGE;
    if ((s16)(u16)(now - before) < 0)
        return EDGE_BEHIND;
    return now >= before || now == 0 ? EDGE_AHEAD : EDGE_BEHIND;
}

/*
 * @routine C0:8648 FlightMoveBackwards
 * @routine C0:8666 FlightNoteNewTiles
 * WHAT IT DOES: Adds the step to the place in the world and notes which new column and row of the world are to be
 * fetched.
 */
void FlightMoveBackwards(FlightStep step)
{
    g.world_x = (u16)(g.world_x + step.x);
    g.world_y = (u16)(g.world_y + step.y);
    g.flight_column_wanted = tiles_passed(g.world_x, &flight.tile_x);
    g.flight_row_wanted = tiles_passed(g.world_y, &flight.tile_y);
}

/*
 * @routine C0:8700 FlightSplitSpeed
 * WHAT IT DOES: Works out how far the flight goes in this frame, across and down.
 * HOW: What is left over goes into the next frame's division, so nothing is lost. The sizes are those of the heading the
 * ground was last laid out for, the signs those of the heading now.
 */
FlightStep FlightSplitSpeed(u8 slowness)
{
    int across = flight.rest_x + abs(g.flight_sine);
    int down = flight.rest_y + abs(g.flight_cosine);
    flight.rest_x = (u8)(across % slowness);
    flight.rest_y = (u8)(down % slowness);
    across /= slowness;
    down /= slowness;

    int quarter = g.flight_heading >> 8 & 3;
    if (quarter >= 2)
        across = -across;
    if (quarter == 1 || quarter == 2)
        down = -down;
    return (FlightStep){ (s16)across, (s16)down };
}

/*
 * @routine C0:869B FlightSetSpeed
 * WHAT IT DOES: Makes the flight faster while up or down is held and slower when it is let go; gives the step.
 * HOW: The divisor goes down by 3 a frame to the best for the direction, and up by 4 a frame until the flight stands.
 * In a "New Game +" both directions are as fast. With the other direction held it brakes by 8 a frame, and turns round only when it
 * stands; the creature's parts then go to other places.
 */
static FlightStep set_speed(void)
{
    enum { BEST_FORWARDS = 0x24, BEST_BACKWARDS = 0x80, FASTER = 3, SLOWER = 4, BRAKES = 8 };

    u16 held = FlightGoHeld();
    if (held == 0) {
        if (flight.slowness >= FLIGHT_STANDS - SLOWER + 1) {
            flight.slowness = FLIGHT_STANDS;
            return (FlightStep){ 0, 0 };
        }
        flight.slowness += SLOWER;
        return FlightSplitSpeed(flight.slowness);
    }

    bool backwards = held & BUTTON_DOWN;
    if (backwards != flight.from_front) {
        if (flight.slowness != FLIGHT_STANDS) {
            flight.slowness = flight.slowness < FLIGHT_STANDS - BRAKES + 1 ? flight.slowness + BRAKES : FLIGHT_STANDS;
            return FlightSplitSpeed(flight.slowness);
        }
        flight.from_front = backwards;
        FlightAimParts();
    }

    int best = backwards && !plus(PLUS_ENHANCED_WORLD_MAP) ? BEST_BACKWARDS : BEST_FORWARDS;
    int faster = flight.slowness - FASTER;
    flight.slowness = (u8)(faster < best ? best : faster);
    return FlightSplitSpeed(flight.slowness);
}

/*
 * @routine C0:8638 FlightMove
 * @routine C0:8658 FlightMoveForwards
 * WHAT IT DOES: Moves the flight over the world, forwards or backwards.
 */
void FlightMove(void)
{
    FlightStep step = set_speed();
    if (!flight.from_front) {
        step.x = -step.x;
        step.y = -step.y;
    }
    FlightMoveBackwards(step);
}
