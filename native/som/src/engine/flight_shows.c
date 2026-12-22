/* The flights that go by themselves: to a goal on the world map, in circles, and through the air without the creature. */
#include "engine/flight_shows.h"

#include "audio/orders.h"
#include "data/data.h"
#include "engine/flight.h"
#include "engine/flight_ground.h"
#include "engine/flight_horizon.h"
#include "engine/flight_load.h"
#include "system/state.h"

enum { CIRCLE = 0x3FF, WORLD_DOTS = 4096, LAST_FRAMES = 0x40 };

/* The shorter way from a place to a goal, round the world if that is nearer. Gives its length in dots. */
static u16 find_way(FlightWay *way, u16 from, u16 to)
{
    way->back = from >= to;
    int dots = way->back ? from - to : to - from;
    if (dots >= WORLD_DOTS / 2) {
        dots = WORLD_DOTS - dots;
        way->back = !way->back;
    }
    way->step = (u16)(dots >> 1);       /* in 256ths of a dot, for one of 512 frames */
    way->part = 0;
    return (u16)dots;
}

/*
 * @routine C0:8E3B FlightShowSetUp
 * @routine C0:8E9E FlightShowFindWay
 * WHAT IT DOES: Sets up a flight that goes by itself.
 * HOW: In circles: 1023 frames, the slanted view, the place of the flight as the middle. To a goal: the way and the 511
 * frames for it, the slanted view and the heading to the goal from the quarter it lies in. Without the creature: the same
 * way, but twice as far for each frame, as only half of the frames move.
 */
static void set_up(void)
{
    enum { GOAL_DOTS = 16 };
    FlightShow *show = &g.flight_show;

    g.flight_by_itself = true;
    if (g.flight_kind & FLIGHT_CIRCLES) {
        show->frames_left = 0x3FF;
        g.flight_height = 0xE0;
        g.flight_from_above = false;
        g.flight_fade = VIEW_STAYS;
        show->radius = 0x80;
        show->middle_x = g.world_x;
        show->middle_y = g.world_y;
        show->uncovered_at = 0;
        return;
    }

    u16 across = find_way(&show->across, g.world_x, g.flight_goal_x * GOAL_DOTS);
    u16 down = find_way(&show->down, g.world_y, g.flight_goal_y * GOAL_DOTS);
    show->frames_left = 0x1FF;
    if (g.flight_kind & FLIGHT_TO_GOAL) {
        g.flight_from_above = false;
        g.flight_fade = VIEW_STAYS;
        int quarter = show->across.back ? (show->down.back ? 0 : 1) : (show->down.back ? 3 : 2);
        g.flight_heading = FlightHeadToGoal(show->across.step, show->down.step, quarter);
        g.flight_goal_heading = g.flight_heading;
        g.pictures_turned = false;
        return;
    }
    show->across.step = across;
    show->down.step = down;
}

/*
 * @routine C0:8266 FlightBeginShow
 */
void FlightBeginShow(void)
{
    if (g.flight_show_asked) {
        g.flight_show_asked = false;
        g.flight_spin = SPIN_NONE;
        g.flight_spin_count = 0;
        set_up();
    }
}

/* The whole dots one way goes on in this frame. */
static s16 go_on(FlightWay *way)
{
    int sum = way->part + way->step;
    way->part = sum & 0xFF;
    return (s16)(way->back ? -(sum >> 8) : sum >> 8);
}

/*
 * @routine C0:8DEE FlightShowDrift
 * WHAT IT DOES: Moves a flight that goes by itself one frame nearer to its goal.
 */
static void drift(void)
{
    s16 across = go_on(&g.flight_show.across);
    s16 down = go_on(&g.flight_show.down);
    FlightMoveBackwards((FlightStep){ across, down });
}

/*
 * @routine C0:8F24 FlightShowCircle
 * WHAT IT DOES: Puts the flight on its circle, one frame of the show in circles.
 * HOW: Every eighth frame the height falls by one and the circle becomes narrower by one; at a width of 16 the fade to
 * the view from above begins. One more dot of the ground comes out of the mist each time.
 */
static void go_round(void)
{
    enum { ABOVE_FROM = 16 };
    FlightShow *show = &g.flight_show;

    if ((show->frames_left & 7) == 0) {
        g.flight_height--;
        if (show->radius != 0 && --show->radius == ABOVE_FROM)
            FlightDarkenView();
    }
    FlightHeadingSines(g.flight_heading);
    /* the sizes are cut to whole dots, whatever the sign */
    g.world_x = (u16)(show->middle_x + g.flight_sine * show->radius / 256);
    g.world_y = (u16)(show->middle_y + g.flight_cosine * show->radius / 256);
    FlightUncoverByte();
}

/* The show in circles: its frames, and the flight by the pad that follows it, with another tune. */
static void circles_step(void)
{
    if (g.flight_kind & FLIGHT_CIRCLES_SECOND)
        g.fade_goal = 12;
    g.flight_heading = (g.flight_heading + 1) & CIRCLE;
    if (!(g.frame_counter & 1))
        FlightTurnHorizon(false, 2);
    if (--g.flight_show.frames_left != 0) {
        go_round();
        return;
    }

    bool first = g.flight_kind & FLIGHT_CIRCLES_FIRST;
    g.flight_kind = first ? FLIGHT_LAND_UP : FLIGHT_HOVERING;
    g.flight_by_itself = false;
    g.event_flags[2] = g.flight_kind >> 6;
    if (!first)
        FlightLoadColours();
    SoundPlaySong(first ? 2 : 3, 0, first ? 0 : 11, 0, 15);
}

/* The flight to a goal: a swinging course from high up down to the ground. */
static bool to_goal_step(void)
{
    enum { HALF_TIME = 0x100, SWING = 0x80, LOWEST = 0x10, HIGHER = 0xD0 };

    int left = --g.flight_show.frames_left;
    if (left == 0) {
        g.flight_from_above = true;
        g.flight_fade = VIEW_STAYS;
        FlightLandByItself();
        return true;
    }
    if (left < LAST_FRAMES)
        g.screen_brightness = (u8)(left >> 2);
    g.flight_height = (u8)(LOWEST + ((left >> 1) * HIGHER >> 8));

    /* half a circle of the sine to one side, then half to the other */
    int angle = left % SWING;
    if (left & SWING)
        angle = SWING - 1 - angle;
    int swing = data.quarter_sine[angle * 2] >> 1;
    if (left & HALF_TIME)
        swing = ~swing;
    g.flight_heading = (u16)(swing + g.flight_goal_heading) & CIRCLE;
    drift();

    if (!(g.frame_counter & 1))
        FlightTurnHorizon(!(left & HALF_TIME) == !(left & SWING), 2);
    return false;
}

/* The flight without the creature: up and down again, seen from above, spinning. They move in the first half only. */
static bool thrown_step(void)
{
    enum { HALF_TIME = 0x100, HIGHEST = 0xF8 };

    g.flight_heading -= 4;
    if (g.flight_show.frames_left == 0) {
        g.flight_by_itself = false;
        FlightLandByItself();
        return true;
    }
    int left = --g.flight_show.frames_left;
    int angle = left & 0xFF;
    if (left >= HALF_TIME)
        angle = 0xFF - angle;
    else if (left < LAST_FRAMES)
        g.screen_brightness = (u8)(left >> 2);

    int height = data.quarter_sine[angle];
    if (height == 256)
        height = 255;
    g.flight_show.scale = (u8)(height * HIGHEST >> 8 | 1);
    if (left >= HALF_TIME)
        drift();
    return false;
}

/*
 * @routine C0:8C78 FlightShowStep
 * WHAT IT DOES: One frame of a flight that goes by itself.
 * HOW: In circles: the view turns by one step a frame round a place that comes nearer; at the end a tune is chosen,
 * the new kind of flight is noted in event flag 2, and the flight goes on by the pad. To a goal: the height falls with
 * the frames left and the course swings to both sides by half a sine; at the end the heroes land. Without the creature: the
 * view spins, the height goes up and down as a sine, and they land at the end. The last 64 frames of the latter two
 * fade out.
 */
bool FlightShowStep(void)
{
    if (!g.flight_by_itself)
        return false;
    if (g.flight_kind & FLIGHT_CIRCLES) {
        circles_step();
        return false;
    }
    return g.flight_kind & FLIGHT_TO_GOAL ? to_goal_step() : thrown_step();
}
