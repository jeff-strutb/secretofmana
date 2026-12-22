/* Starting a flight: its first values, its music, and the tables the screen reads line by line. */
#include "som.h"

/*
 * @routine C2:A914 FlightMusicStart
 * WHAT IT DOES: Starts the music of a flight.
 * HOW: Bits 7 and 6 of $E3 choose one of three pieces. Nothing is done if $8C is not 0.
 * WAITS: as the sound code does.
 * Entry: nothing. Exit: nothing.
 */
void FlightMusicStart(void)
{
    if (rd8(second_x_tile_or_flight_show) != 0) {
        return;
    }
    u8 flight = rd8(flight_kind);
    if (flight & 0x80) {
        wr16(sound_order, 0x0201);
        wr16(sound_order + 2, 0xFF0D);
    } else if (flight & 0x40) {
        wr16(sound_order, 0x0301);
        wr16(sound_order + 2, 0xFF0B);
    } else {
        wr16(sound_order, 0x0101);
        wr16(sound_order + 2, 0xFF09);
    }
    SoundOrderDoor();
}

/*
 * @routine C2:AA17 FlightFirstValues
 * WHAT IT DOES: Sets the values a flight starts with.
 * HOW: Clears the marks from $D0 on, sets the height, the view and the place over the
 * world, and takes the kind of flight from the two low bits of $CF02 into the top of $E3.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFirstValues(void)
{
    enum { HEIGHT = 0x44, SEEN_FROM_ABOVE = 0x80, FIRST_X = 0x200, FIRST_Y = 0x208 };
    static const u32 cleared[] = {
        event_state, event_pointer + 1, led_hero, event_return_pointer, event_return_pointer + 1, leave_way_and_facing, screen_effects, fade_count,
        screen_brightness, map_arrival_kind, pads_held_before + 1, hold_marks, flight_spin, flight_heading
    };
    for (unsigned i = 0; i < sizeof cleared / sizeof cleared[0]; i++) {
        wr16(cleared[i], 0);
    }
    wr16(flight_height, HEIGHT);
    wr16(flight_view, SEEN_FROM_ABOVE);
    wr16(world_x, FIRST_X);
    wr16(world_y, FIRST_Y);
    wr8(flight_kind, (u8)(rd8(event_flags + 2) << 6));
}

/*
 * @routine C2:ADAA FlightLineTablesSetUp
 * WHAT IT DOES: Sets six channels to change the screen on every line of a flight.
 * HOW: Copies four tables of ten bytes to $0FD8; they say where the values for the lines
 * lie. Channels 0 to 3 then serve the four numbers that turn and stretch the ground,
 * channel 4 the scroll of the first layer, channel 5 the colour that is added.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightLineTablesSetUp(void)
{
    enum { TABLES_LAST = 0x26, CHANNEL_LAST = 6 };
    static const u32 channels[][2] = {
        { DMAP0, flight_channels }, { DMAP1, (flight_channels + 8) }, { DMAP2, (flight_channels + 16) },
        { DMAP3, (flight_channels + 24) }, { DMAP4, (flight_channels + 32) }, { DMAP5, (flight_channels + 40) }
    };
    for (int at = TABLES_LAST; at >= 0; at -= 2) {
        wr16(ground_line_tables + (u32)at, rd16(ground_line_table_heads + (u32)at));
    }
    for (int at = CHANNEL_LAST; at >= 0; at -= 2) {
        for (int channel = 0; channel < 6; channel++) {
            wr16(channels[channel][0] + (u32)at, rd16(channels[channel][1] + (u32)at));
        }
    }
}

/*
 * @routine C2:AF7D FlightHazeSetUp
 * WHAT IT DOES: Makes the haze of a flight, brightest at the horizon.
 * HOW: The table's head of eight bytes is copied. Then for 64 lines the colour that is
 * added is the square of the lines left, divided by 144, for red, green and blue alike;
 * the lines after them get none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightHazeSetUp(void)
{
    enum { HEAD_LAST = 7, HAZE_LINES = 0x40, ALL_LINES = 0x98, ALL_COLOURS = 0xE0 };
    for (int at = HEAD_LAST; at >= 0; at--) {
        wr8(enemy_tiles_6_or_haze_head + (u32)at, rd8(haze_table_start + (u32)at));
    }
    u8 line;
    for (line = 0; line < HAZE_LINES; line++) {
        u8 haze = FlightHazeStrength((u8)((line ^ 0x3F) + 1));
        wr8(haze_lines + line, haze | ALL_COLOURS);
    }
    for (; line < ALL_LINES; line++) {
        wr8(haze_lines + line, ALL_COLOURS);
    }
}
