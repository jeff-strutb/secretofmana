/* The flight without the creature: finding the way to the goal, and a picture uncovered byte by byte. */
#include "som.h"

/*
 * @routine C0:8FF3 FlightUncoverByte
 * WHAT IT DOES: Copies one more byte of a picture of 1024 bytes to the place it is
 * shown from.
 * HOW: The offset goes on by 45 each time and wraps at 1024. As 45 is odd every
 * byte has its turn once in 1024 calls, scattered over the picture.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightUncoverByte(void)
{
    u16 at = (u16)(rd16(map_y_tile_or_show_part_y) + 45) & 0x3FF;
    wr16(map_y_tile_or_show_part_y, at);
    wr8(flight_ground_shown + at, rd8(object_count_or_ground + at));
}

/*
 * @routine C0:900A FlightHeadToGoal
 * WHAT IT DOES: Turns the flight towards a goal that lies a given way off.
 * HOW: The distances across ($84) and down ($88) change places in every second
 * quarter of the circle. Both are halved until they fit a byte, the smaller is
 * divided by the larger in sixteenths, and a table of 17 angles gives the
 * heading within the eighth; past the eighth it is counted from the other side.
 * Two distances of 0 divide by 0, which the hardware answers with a number
 * that is held at the last entry.
 * WAITS: no.
 * Entry: the quarter of the circle in $F7. Exit: the heading in $F6 and again in
 * $96, $97.
 */
void FlightHeadToGoal(void)
{
    wr16(scratch_a, rd16(scroll_step_x));
    bool turned = rd16(flight_heading + 1) & 1;
    u16 other = rd16(map_x_tile_or_show_way_y);
    if (turned) {
        wr16(scratch_a, other);
        other = rd16(scroll_step_x);
    }
    wr16(scratch_c, other);
    wr16(scratch_e, 0);
    while (rd16(scratch_a) >= 0x100 || rd16(scratch_c) >= 0x100) {
        wr16(scratch_a, rd16(scratch_a) >> 1);
        wr16(scratch_c, rd16(scratch_c) >> 1);
    }

    u16 smaller = rd16(scratch_a);
    if (smaller >= rd16(scratch_c)) {
        wr16(scratch_a, rd16(scratch_c));
        wr16(scratch_c, smaller);
        dec16(scratch_e);
    }
    wr16(WRDIVL, (u16)(rd16(scratch_a) << 4));
    wr8(WRDIVB, rd8(scratch_c));
    u8 sixteenths = rd8(RDDIVL);
    if (sixteenths > 16) {
        sixteenths = 16;
    }
    u8 angle = rd8(angle_of_ratio + sixteenths);
    if (rd8(scratch_e) & 0x80) {
        angle ^= 0xFF;
    }
    wr8(picture_part_to_or_heading, angle);
    wr8(flight_heading, angle);
    wr8(picture_part_to_or_heading + 1, rd8(flight_heading + 1));
}
