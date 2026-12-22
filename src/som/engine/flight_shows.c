/* The flights that go by themselves: to a goal on the world map, and the ones that end in a scene. */
#include "som.h"

/* Bits of $E3: which show it is. */
enum {
    SHOW_TO_GOAL = 0x01,
    SHOW_CIRCLES = 0x06,
    SHOW_CIRCLES_FADING = 0x04
};

/* Bits of $8D: the goal lies towards smaller numbers. */
enum {
    GOAL_BACK_ACROSS = 0x80,
    GOAL_BACK_DOWN = 0x40
};

/*
 * @routine C0:8266 FlightBeginShow
 * WHAT IT DOES: Begins a flight that goes by itself, if one was asked for.
 * HOW: Bit 7 of $FE asks for it and is taken back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightBeginShow(void)
{
    if (rd8(flight_spin) & 0x80) {
        wr8(flight_spin, 0);
        FlightShowSetUp();
    }
}

/* The show in circles: its frames, and the scene that follows it. */
static void circles_step(u8 show)
{
    if (show & SHOW_CIRCLES_FADING) {
        wr8(fade_goal, 0x0C);
    }
    wr16(flight_heading, (u16)(rd16(flight_heading) + 1) & 0x3FF);
    if (!(rd16(frame_counter) & 1)) {
        FlightTurnHorizon(0, 2);
    }
    if (dec16(second_y_tile_or_show_frames) != 0) {
        FlightShowCircle();
        return;
    }

    wr8(sound_order + 2, 0);
    show = rd8(flight_kind);
    wr8(flight_kind, 0);
    bool first = show & 2;
    wr8(sound_order + 1, first ? 2 : 3);
    u8 next = rd8(flight_kind) >> 1;
    next |= first ? 0x80 : 0;
    wr8(flight_kind, next);
    if (!(next & 0x80)) {
        wr8(sound_order + 2, 0x0B);
        set8(flight_kind, 0x40);
    }
    wr8(second_x_tile_or_flight_show, 0);
    wr8(event_flags + 2, rd8(flight_kind) >> 6);
    wr8(sound_order, 1);
    wr8(sound_order + 3, 0x0F);
    wr8(NMITIMEN, 0);
    if (rd8(flight_kind) & 0x40) {
        FlightLoadColoursFar();
    }
    SoundOrderDoor();
    wr8(NMITIMEN, 0xB1);
}

/* The flight to a goal: a swinging course from high up down to the ground. */
static void to_goal_step(void)
{
    if (dec16(second_y_tile_or_show_frames) == 0) {
        wr8(flight_view, 0x80);
        FlightLandByItself();
        return;
    }
    u8 high = rd8(second_y_tile_or_show_frames + 1);
    u8 low = rd8(second_y_tile_or_show_frames);
    if (!(high & 1) && low < 0x40) {
        wr8(INIDISP, low >> 2);
    }

    high = rd8(second_y_tile_or_show_frames + 1);
    low = rd8(second_y_tile_or_show_frames);
    wr8(WRMPYA, (u8)((high & 1) << 7 | low >> 1));
    wr8(WRMPYB, 0xD0);
    wr8(flight_height, (u8)(0x10 + rd8(RDMPYH)));

    u16 left = rd16(second_y_tile_or_show_frames);
    wr16(scratch_a, 0);
    if (left & 0x100) {
        dec16(scratch_a);
    }
    if (left & 0x80) {
        left ^= 0x7F;
    }
    u16 swing = rd16(quarter_sine + (u32)((left & 0x7F) << 2)) >> 1;
    if (rd16(scratch_a) & 0x8000) {
        swing ^= 0xFFFF;
    }
    wr16(flight_heading, (u16)(swing + rd16(picture_part_to_or_heading)) & 0x3FF);
    FlightShowDrift();

    u8 side = (u8)((rd8(second_y_tile_or_show_frames + 1) & 1) << 7);
    side ^= rd8(second_y_tile_or_show_frames) ^ 0x80;
    side = side >> 2 & 0x20;
    if (!(rd8(frame_counter) & 1)) {
        FlightTurnHorizon(side, 2);
    }
}

/* The flight without the creature: up and down again, seen from above, spinning. */
static void thrown_step(void)
{
    wr16(flight_heading, (u16)(rd16(flight_heading) - 4));
    u16 before = rd16(second_y_tile_or_show_frames);
    u16 left = (u16)(before - 1);
    wr16(second_y_tile_or_show_frames, left);
    if (before == 0) {
        wr8(second_x_tile_or_flight_show, 0);
        FlightLandByItself();
        return;
    }
    wr16(second_y_tile_or_show_frames, left);
    u8 angle = LO(left);
    if (left >= 0x100) {
        angle ^= 0xFF;
    } else if (angle < 0x40) {
        wr8(INIDISP, angle >> 2);
    }
    u16 height = rd16(quarter_sine + angle * 2u);
    wr8(WRMPYA, height == 0x100 ? 0xFF : LO(height));
    wr8(WRMPYB, 0xF8);
    wr8(map_pictures_state_or_scale, rd8(RDMPYH) | 1);
    if (rd8(second_y_tile_or_show_frames + 1) != 0) {
        FlightShowDrift();
    }
}

/*
 * @routine C0:8C78 FlightShowStep
 * WHAT IT DOES: One frame of a flight that goes by itself.
 * HOW: The frames that are left are counted at $8E. There are three shows. In circles
 * (bits 1 and 2 of $E3): the view turns by one step a frame round a place that
 * comes nearer; at the end a tune is chosen, bits 6 and 7 of $E3 are set anew and
 * kept at $7E:CF02, and the flight goes on by the pad. To a goal (bit 0): the height
 * falls with the frames left and the course swings to both sides by half a sine; at
 * the end the heroes land. With none of the bits the heroes fly without the
 * creature: the view spins, the height goes up and down as a sine, they drift for
 * the first half of the time only and land at the end. The last $40 frames of the
 * latter two fade out.
 * WAITS: no, but a landing does not come back.
 * Entry: nothing. Exit: nothing.
 */
void FlightShowStep(void)
{
    if (rd8(second_x_tile_or_flight_show) == 0) {
        return;
    }
    u8 show = rd8(flight_kind);
    if (show & SHOW_CIRCLES) {
        circles_step(show);
    } else if (show & SHOW_TO_GOAL) {
        to_goal_step();
    } else {
        thrown_step();
    }
}

/*
 * @routine C0:8DEE FlightShowDrift
 * WHAT IT DOES: Moves a flight that goes by itself one frame nearer to its goal.
 * HOW: The way for a frame is at $84 across and $88 down, in 256ths of a dot. The
 * fractions are carried on at $86 and $8A, one byte each; the whole dots,
 * at most 15, get the sign from bits 7 and 6 of $8D. The sum across takes the
 * high byte beside the fraction along.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightShowDrift(void)
{
    u16 across = rd16(scroll_step_x);
    across = (u16)(across + rd16(scroll_step_y));
    u16 down = rd16(map_x_tile_or_show_way_y);
    down = (u16)(down + rd16(map_y_tile_or_show_part_y));
    wr8(map_y_tile_or_show_part_y, LO(down));
    wr8(scratch_a, HI(down));
    wr8(scroll_step_y, LO(across));

    u16 dots = HI(across) & 0x0F;
    if (rd8(flight_goal_back) & GOAL_BACK_ACROSS) {
        dots = (u16)-dots;
    }
    wr16(flight_step_x, dots);
    dots = rd8(scratch_a) & 0x0F;
    if (rd8(flight_goal_back) & GOAL_BACK_DOWN) {
        dots = (u16)-dots;
    }
    wr16(flight_step_y, dots);
    FlightMoveBackwards(0, 0);
}

/*
 * @routine C0:8E3B FlightShowSetUp
 * WHAT IT DOES: Sets up a flight that goes by itself.
 * HOW: In circles: 1023 frames at height $E0, the slanted view, the place at $84 and $88
 * as the middle and $80 at $86 as the width of the circle. To a goal: the way
 * and the 511 frames for it, the slanted view, and the heading to the goal from
 * the quarter it lies in. Without the creature: the same way, but twice as
 * far for each frame, as only half of the frames move.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightShowSetUp(void)
{
    wr8(second_x_tile_or_flight_show, 1);
    wr8(flight_goal_back, 0);
    u8 show = rd8(flight_kind);
    if (show & SHOW_CIRCLES) {
        wr8(second_y_tile_or_show_frames + 1, 0x03);
        wr8(second_y_tile_or_show_frames, 0xFF);
        wr8(flight_height, 0xE0);
        wr8(flight_view, 0);
        wr8(scroll_step_y, 0x80);
        wr16(scroll_step_x, rd16(world_x));
        wr16(map_x_tile_or_show_way_y, rd16(world_y));
        wr16(map_y_tile_or_show_part_y, 0);
        return;
    }
    (void)FlightShowFindWay();
    if (show & SHOW_TO_GOAL) {
        wr8(flight_view, 0);
        u8 back = rd8(flight_goal_back);
        u8 quarter;
        if (back & GOAL_BACK_ACROSS) {
            quarter = back & GOAL_BACK_DOWN ? 0 : 1;
        } else {
            quarter = back & GOAL_BACK_DOWN ? 3 : 2;
        }
        wr8(flight_heading + 1, quarter);
        FlightHeadToGoal();
        return;
    }
    wr16(scroll_step_x, rd16(scratch_a));
    wr16(map_x_tile_or_show_way_y, rd16(scratch_c));
}

/*
 * The shorter way from a place to a goal, round the world if that is nearer.
 * `flag` at $8D changes when the way leads to smaller numbers.
 */
static void shorter_way(u32 place, u32 goal, u32 distance, u16 flag)
{
    enum { WORLD = 0x1000, HALF = WORLD / 2 };

    u16 from = rd16(place);
    u16 to = rd16(goal);
    bool back = from >= to;
    u16 dots = back ? (u16)(from - to) : (u16)(to - from);
    if (dots >= HALF) {
        dots = (u16)((dots ^ (WORLD - 1)) + 1);
        back = !back;
    }
    wr16(distance, dots);
    if (back) {
        wr16(flight_goal_back, rd16(flight_goal_back) ^ flag);
    }
}

/*
 * @routine C0:8E9E FlightShowFindWay
 * WHAT IT DOES: Works out the way from the place of the flight to its goal.
 * HOW: The goal is at $0110 across and $0111 down, in steps of 16 dots. The world comes
 * round after 4096 dots, so the way is never longer than half of that. The
 * distance in dots, halved, is the way for one of 512 frames in 256ths.
 * WAITS: no.
 * Entry: nothing. Exit: the whole distances at $00 and $02, the ways for a frame at $84
 * and $88, the directions in $8D, 511 frames at $8E; a is $FF.
 */
u8 FlightShowFindWay(void)
{
    enum { FRAMES = 0x01FF };

    wr16(scratch_e, (u16)((rd16(flight_goal_x) & 0xFF) << 4));
    wr16(scratch_g, (u16)((rd16(flight_goal_y) & 0xFF) << 4));
    shorter_way(world_x, scratch_e, scratch_a, GOAL_BACK_ACROSS);
    shorter_way(world_y, scratch_g, scratch_c, GOAL_BACK_DOWN);
    wr16(scroll_step_x, rd16(scratch_a) >> 1);
    wr16(map_x_tile_or_show_way_y, rd16(scratch_c) >> 1);
    wr16(scroll_step_y, 0);
    wr16(map_y_tile_or_show_part_y, 0);
    wr16(second_y_tile_or_show_frames, FRAMES);
    return LO(FRAMES);
}

/* A word in memory with its sign turned round. */
static void negate(u32 at)
{
    wr16(at, (u16)-rd16(at));
}

/* The width of the circle times a sine from the table, whose 1 is $0100. */
static void widen(u32 sine, u32 sine_high)
{
    u8 dots;
    if (rd8(sine_high) != 0) {
        dots = rd8(scroll_step_y);
    } else {
        wr8(WRMPYB, rd8(sine));
        dots = rd8(RDMPYH);
    }
    wr8(sine, dots);
}

/*
 * @routine C0:8F24 FlightShowCircle
 * WHAT IT DOES: Puts the flight on its circle, one frame of the show in circles.
 * HOW: The heading's sine and cosine from the table, times the width at $86, are added
 * to the middle at $84 and $88 with the signs of the quarter. Every eighth frame the
 * height falls by one and the circle becomes narrower by one; at a width of 16
 * the fade to the view from above begins. One more byte of the ground comes
 * out of the mist each time.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightShowCircle(void)
{
    u32 rising = (u32)(rd16(flight_heading) & 0xFF) << 1;
    u32 falling = (rising ^ 0x1FE) + 2;
    if (rd16(flight_heading) & 0x100) {
        u32 other = rising;
        rising = falling;
        falling = other;
    }
    wr16(scratch_a, rd16(quarter_sine + rising));
    wr16(scratch_c, rd16(quarter_sine + falling));

    if ((rd8(second_y_tile_or_show_frames) & 7) == 0) {
        dec8(flight_height);
    }
    if ((rd8(second_y_tile_or_show_frames) & 7) == 0) {
        u8 width = rd8(scroll_step_y);
        if (width != 0) {
            width--;
            wr8(scroll_step_y, width);
            if (width == 16) {
                wr8(flight_view, 1);
                wr8(strike_bit_or_brightness, 14);
            }
        }
    }

    wr8(WRMPYA, rd8(scroll_step_y));
    widen(scratch_a, scratch_b);
    widen(scratch_c, scratch_d);
    wr8(scratch_b, 0);
    wr8(scratch_d, 0);

    switch (rd16(flight_heading) & 0x300) {
    case 0x000:
        break;
    case 0x100:
        negate(scratch_c);
        break;
    case 0x300:
        negate(scratch_a);
        break;
    default:
        negate(scratch_c);
        negate(scratch_a);
        break;
    }
    u16 middle = rd16(scroll_step_x);
    wr16(world_x, (u16)(middle + rd16(scratch_a)));
    middle = rd16(map_x_tile_or_show_way_y);
    wr16(world_y, (u16)(middle + rd16(scratch_c)));
    FlightUncoverByte();
}
