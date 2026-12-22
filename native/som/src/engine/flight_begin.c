/* Starting a flight: the values a game begins with, and the music. */
#include "engine/flight_parts.h"

#include "audio/orders.h"
#include "engine/events.h"
#include "engine/flight_shows.h"

/*
 * @routine C2:A914 FlightMusicStart
 * WHAT IT DOES: Starts the music of a flight, one of three pieces by the state of the world. A flight that goes by itself
 * has none.
 */
void FlightMusicStart(void)
{
    enum { SONG_USUAL = 1, SONG_LAND_UP = 2, SONG_HOVERING = 3, LOUD = 15 };

    if (g.flight_by_itself)
        return;
    if (g.flight_kind & FLIGHT_LAND_UP)
        SoundPlaySong(SONG_LAND_UP, 0, 13, LOUD, LOUD);
    else if (g.flight_kind & FLIGHT_HOVERING)
        SoundPlaySong(SONG_HOVERING, 0, 11, LOUD, LOUD);
    else
        SoundPlaySong(SONG_USUAL, 0, 9, LOUD, LOUD);
}

/*
 * @routine C2:AA17 FlightFirstValues
 * WHAT IT DOES: Sets the values a game begins with: no event, nobody held, no fade, and where the first flight will start.
 * HOW: The kind of flight comes from the two low bits of the story's value 2.
 */
void FlightFirstValues(void)
{
    enum { FIRST_X = 0x200, FIRST_Y = 0x208, FLAG_FLIGHT_KIND = 2, KIND_AT = 6 };

    EventsForgetAll();
    g.led_hero = &g.actors[0];
    g.leave_way = 0;
    g.arrive_facing = ARRIVE_AS_BEFORE;
    g.map_walk_way = 0;
    g.leave_state = 0;
    g.screen_effects = 0;
    g.fade_count = 0;
    g.fade_pace = 0;
    g.screen_brightness = 0;
    g.fade_goal = 0;
    g.map_arrival_kind = 0;
    for (int player = 0; player < PLAYERS; player++)
        g.pads_held_before[player] = 0;
    g.hold_marks = 0;

    g.flight_spin = SPIN_NONE;
    g.flight_spin_count = 0;
    g.flight_show_asked = false;
    g.flight_heading = 0;
    g.flight_height = FLIGHT_START_HEIGHT;
    g.flight_from_above = true;
    g.flight_fade = VIEW_STAYS;
    g.world_x = FIRST_X;
    g.world_y = FIRST_Y;
    g.flight_kind = (u8)(g.event_flags[FLAG_FLIGHT_KIND] << KIND_AT);
}
