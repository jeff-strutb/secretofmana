/* The flight: the shadow of the creature on the ground, cut out with a window. */
#include "som.h"

/* Work RAM and tables, as pointers into bank 0. */
enum {
    NO_WINDOW = 0x1830,             /* one line pair with the left side right of the right one */
    SHADOW_LINES = 0x1832,          /* left and right side for each of 16 lines */
    HALF_WIDTHS = 0x96E2,           /* half the shadow's width, 16 lines a shape */
    MIDDLE_STRAIGHT = 0x96B2,       /* the middle of the shadow, 16 lines a table */
    MIDDLE_LEFT = 0x96C2,
    MIDDLE_RIGHT = 0x96D2,
    LINE_SCALES = 0x973A,           /* 16 scales for each of 16 heights, 0 for a line left out */
    NEXT_SHAPE = 16
};
enum { LINES = 16 };

/*
 * @routine C0:9550 FlightShadowSetUp
 * WHAT IT DOES: Makes the shadow's window ready at the start of a flight: a round
 * shadow in the middle, and the window switched off.
 * HOW: Writes the sides of the 16 lines, an empty line before and after them, and
 * sets transfer channel 7 to write both sides of window 1 on every line from
 * the table at $1820.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightShadowSetUp(void)
{
    wr8(flight_window_state, 0);
    wr8(W12SEL, 0);
    for (u8 line = 0; line < LINES; line++) {
        u8 half = rd8(shadow_half_widths + line);
        wr8(scratch_a, half);
        wr8(shadow_line_sides + 3 + 2u * line, half | 0x80);
        wr8(shadow_line_sides + 2 + 2u * line, (u8)(0x80 - rd8(scratch_a)));
    }
    wr8(shadow_line_sides, 1);
    wr8(shadow_line_sides + 32, 1);
    wr8(shadow_line_sides + 1, 0);
    wr8(shadow_line_sides + 33, 0);
    for (u8 i = 0; i < 8; i++) {
        wr8(DMAP7 + i, rd8(shadow_channel + i));
    }
}

/*
 * @routine C0:95A0 FlightShadowDraw
 * WHAT IT DOES: Shapes the creature's shadow for this frame of the flight.
 * HOW: There is none seen from above, without the creature, from a height of $70
 * on, or while the last one still waits for the vertical blank ($2D). The height
 * gives the line on the screen and a row of 16 scales. Each line's half width,
 * from one of four shapes, is multiplied by its scale and set off on both sides
 * of a middle that leans to the side the creature turns to. Seen from the front
 * it has a shape of its own; and while up or down is held without left or right
 * the shape changes to another and back every eight frames. Lines of scale 0
 * are left out and the later ones move up. The table at $1820 for the transfer
 * has the empty lines above, the 16 lines and the end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightShadowDraw(void)
{
    if (rd8(flight_view) & 0x80) {
        return;
    }
    if (rd16(second_x_tile_or_flight_show) != 0) {
        return;
    }
    if (rd8(flight_window_state) != 0) {
        return;
    }
    wr16(shadow_transfer + 1, NO_WINDOW);
    wr16(shadow_transfer + 4, NO_WINDOW);
    wr16(shadow_transfer + 7, SHADOW_LINES);
    wr16(work_c, HALF_WIDTHS);
    if (!(rd8(pads_held + 1) & 3)) {
        if (rd8(pads_held + 1) & 0x0C) {
            u16 wings = (u16)(rd16(frame_counter) << 2) & 0x20;
            wr16(work_c, (u16)(wings + rd16(work_c)));
        }
    }

    u8 height = rd8(flight_height);
    if (height >= 0x70) {
        return;
    }
    u8 step = (u8)((height >> 2) - 4);
    if (step >= 0x18) {
        step = 0x17;
    }
    wr8(party_gathering, rd8(shadow_lines + step));
    if (step >= 0x10) {
        step = 0x0F;
    }
    wr16(scratch_o, (u16)(step * LINES + LINE_SCALES));
    wr8(event_wait_frames, 0);
    wr8(shadow_transfer + 9, 0);
    wr8(shadow_transfer + 6, 0x80 | 0x11);
    wr8(shadow_transfer, 0x7F);
    wr8(shadow_transfer + 3, (u8)(rd8(party_gathering) - 0x8F));
    wr8(A1T7L, 0x20);
    wr8(flight_window_state, 1);

    u8 turn = rd8(pads_held + 1) & 3;
    if (rd8(flight_facing_or_shake_y) == 4) {
        wr16(work_c, (u16)(rd16(work_c) + NEXT_SHAPE));
    }
    wr16(work_a, turn == 0 ? MIDDLE_STRAIGHT : turn == 2 ? MIDDLE_LEFT : MIDDLE_RIGHT);
    wr16(scratch_m, SHADOW_LINES);
    for (int i = 2 * LINES; i >= 0; i -= 2) {
        wr16(AT(0x00, rd16(scratch_m)) + (u32)i, 0x0001);
    }
    wr16(scratch_g, 0);
    do {
        u8 line = rd8(scratch_g);
        u8 scale = rd8(AT(0x00, rd16(scratch_o)) + line);
        if (scale != 0) {
            wr8(WRMPYA, rd8(AT(0x00, rd16(work_c)) + line));
            wr8(WRMPYB, scale);
            u8 low = rd8(RDMPYL);
            u8 half = (u8)(rd8(RDMPYH) << 1 | low >> 7);
            wr8(scratch_a, half);
            u8 right = (u8)(half + rd8(AT(0x00, rd16(work_a)) + line));
            u8 left = rd8(AT(0x00, rd16(work_a)) + line);
            left = (u8)(left - rd8(scratch_a));
            wr16(AT(0x00, rd16(scratch_m)), W(right, left));
            inc8(scratch_m);
            inc8(scratch_m);
        }
    } while (inc8(scratch_g) < LINES);
}
