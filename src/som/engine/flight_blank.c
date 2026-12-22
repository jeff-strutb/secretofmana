/* The flight: what happens in the vertical blank and at the horizon's line. */
#include "som.h"

enum { CHANNEL_7 = 0x80 };

/* Clears one bit of a place and tells whether it was set. */
static bool take_bit(u32 at, u8 bit)
{
    u8 value = rd8(at);
    wr8(at, (u8)(value & ~bit));
    return (value & bit) != 0;
}

/* Lets channel 7 bring some bytes to a place in video memory. */
static void send_to_video(u16 from, u32 target, u16 bytes)
{
    wr16(A1T7L, from);
    wr16(VMADDL, rd16(target));
    wr16(DAS7L, bytes);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C0:882B FlightSendPictures
 * WHAT IT DOES: Sends the flight's sprites and changed pictures to the screen hardware.
 * HOW: The sprite table; then $80 bytes of the moving pictures of the ground
 * and, in two of the flight's shows, $40 bytes of the ground that comes out of
 * the mist. These go to the upper bytes of video memory, where the ground's
 * dots are. The new columns of the horizon come last.
 * WAITS: no.
 * Entry: nothing. Exit: as from sending the horizon.
 */
u8 FlightSendPictures(void)
{
    wr16(OAMADDL, 0);
    wr16(A1T7L, 0x0800);
    wr16(DMAP7, 0x0400);
    wr8(A1B7, 0);
    wr16(DAS7L, 0x0220);
    wr8(MDMAEN, CHANNEL_7);
    wr8(VMAIN, 0x80);
    wr16(DMAP7, 0x1900);
    wr16(A1T7L, rd16(film_from_or_corner_x));
    wr8(A1B7, 0x7E);
    wr16(VMADDL, rd16(second_row_or_film_to));
    wr16(DAS7L, 0x80);
    wr8(MDMAEN, CHANNEL_7);
    if (rd16(flight_kind) & 6) {
        send_to_video(rd16(picture_part_from), flight_mist_to, 0x40);
    }
    return FlightSendHorizon();
}

/*
 * @routine C0:8890 FlightSendHorizon
 * WHAT IT DOES: Sends the new columns of the two layers above the horizon.
 * HOW: 16 tile numbers each, straight down, from bank C6; an address of 0 means
 * that nothing new is there.
 * WAITS: no.
 * Entry: nothing. Exit: a the low byte of the last number used, 16 or 0.
 */
u8 FlightSendHorizon(void)
{
    enum { COLUMN = 16 };

    wr8(VMAIN, 0x01);
    wr8(A1B7, 0xC6);
    wr16(DMAP7, 0x1800);
    u16 picture = rd16(layer_2_shown_x);
    if (picture != 0) {
        send_to_video(picture, layer_2_shown_y, COLUMN);
    }
    picture = rd16(map_header_marks);
    if (picture == 0) {
        return 0;
    }
    send_to_video(picture, leader_record, COLUMN);
    return COLUMN;
}

/*
 * @routine C0:88CF FlightVerticalBlank
 * WHAT IT DOES: The vertical blank's interrupt while flying.
 * HOW: Sets the brightness, counts the frame at $F4 and sends pictures, new parts of
 * the ground and colours each time. Only when the main loop has finished a
 * frame (bit 0 of $EC) the ground is moved. It is reached through the
 * far jump at $0100. All registers are saved.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightVerticalBlank(void)
{
    (void)rd8(RDNMI);
    wr16(TMW, 0);
    wr8(INIDISP, rd8(screen_brightness));
    inc16(frame_counter);
    u8 last = FlightSendPictures();
    last = FlightMapSend(last);
    FlightSendColours(last);
    if (rd8(blank_wanted) & 1) {
        FlightShowGround();
    }
}

/* Writes a word in two halves to a register that takes them one after the other. */
static void write_twice(u32 reg, u32 low, u32 high)
{
    wr8(reg, rd8(low));
    wr8(reg, rd8(high));
}

/* The whole screen is ground, seen from above: one matrix and one scroll. */
static void show_from_above(void)
{
    wr8(HDMAEN, rd8(line_effect_channels) & 0xC0);
    write_twice(M7A, flight_matrix_cosine, flight_matrix_cosine + 1);
    write_twice(M7D, flight_matrix_cosine, flight_matrix_cosine + 1);
    write_twice(M7B, flight_matrix_sine, flight_matrix_sine + 1);
    bool carry = false;
    wr8(M7C, add8(rd8(flight_matrix_sine) ^ 0xFF, 1, &carry));
    wr8(M7C, add8(rd8(flight_matrix_sine + 1) ^ 0xFF, 0, &carry));
    write_twice(BG1HOFS, text_or_ground_scroll_x, text_or_ground_scroll_x + 1);
    write_twice(BG1VOFS, text_or_ground_scroll_y, text_or_ground_scroll_y + 1);
    wr8(BGMODE, 7);
}

/* Hills and sky above, ground below: the tables for each line are pointed to the new set. */
static void show_slanted(void)
{
    u8 set = rd8(flight_ground_ready) >> 2 | 0x0C;
    wr8(ground_line_tables + 8, set);
    wr8(ground_line_tables + 18, set);
    wr8(ground_line_tables + 18, set);
    wr8(ground_line_tables + 38, set);
    u8 page = rd8(flight_ground_ready) | 0x10;
    wr8(ground_line_tables + 2, page);
    wr8(ground_line_tables + 5, page);
    page++;
    wr8(ground_line_tables + 12, page);
    wr8(ground_line_tables + 15, page);
    page++;
    wr8(ground_line_tables + 22, page);
    wr8(ground_line_tables + 25, page);
    page++;
    wr8(ground_line_tables + 32, page);
    wr8(ground_line_tables + 35, page);

    u8 height = rd8(flight_height) >> 3;
    wr8(enemy_strike_bit, height);
    u8 lines = (u8)((height ^ 0x1F) + 0x4C);
    wr8(ground_line_tables, lines);
    wr8(ground_line_tables + 10, lines);
    wr8(ground_line_tables + 20, lines);
    wr8(ground_line_tables + 30, lines);
    wr8(VTIMEL, (u8)(lines + 1));
    wr8(enemy_tiles_6_or_haze_head, rd8(ground_line_tables) & 0x7F);
    wr8(HDMAEN, rd8(line_effect_channels) | 0x3F);
    wr8(BGMODE, 1);

    u16 scroll = rd16(map_scroll_x + 1);
    wr8(BG1HOFS, LO(scroll));
    wr8(BG1HOFS, HI(scroll));
    scroll = rd16(map_second_scroll_x + 1);
    wr8(BG2HOFS, LO(scroll));
    wr8(BG2HOFS, HI(scroll));

    u8 above = rd8(enemy_strike_bit) ^ 0x1F;
    wr8(ground_rows, above);
    wr8(ground_rows_second, above);
    wr8(ground_rows + 1, 0);
    wr8(ground_rows_second + 1, 0);
    u8 down = rd8(enemy_strike_bit) >> 1;
    down = (u8)(down + rd8(enemy_strike_bit) - 1);
    wr8(enemy_strike_bit, down);
    wr8(BG2VOFS, down);
    wr8(BG2VOFS, 0);
}

/*
 * @routine C0:890B FlightShowGround
 * WHAT IT DOES: Shows the frame the main loop has made ready: how the ground lies, and
 * the hills above it.
 * HOW: Only if a set of ground tables is ready (bit 7 of $60). While the view
 * fades the brightness is $51; while the view spins it goes by the count at $FE.
 * From above one matrix and one scroll are written; the fourth number of the matrix
 * is the third one negated. Slanted, the pages of the new set of tables go into
 * the lists the line effects work through, and the height decides at which
 * line the ground begins. Then the middle of the ground is written and
 * the frame is marked as shown. If no tables are ready the frame stays unmarked and
 * the main loop goes on waiting.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightShowGround(void)
{
    wr8(TM, 0x13);
    if (!take_bit(flight_ground_ready, 0x80)) {
        return;
    }
    if (rd8(flight_view) & 3) {
        wr8(INIDISP, rd8(strike_bit_or_brightness));
    } else {
        u8 spin = rd8(flight_spin);
        if (spin != 0) {
            wr8(INIDISP, (spin >> 2 & 0x0F) ^ 0x0F);
        }
    }
    wr8(M7SEL, 0);
    if (rd8(flight_view) & 0x80) {
        show_from_above();
    } else {
        show_slanted();
    }
    wr8(M7X, rd8(world_x));
    wr8(M7X, rd8(world_x + 1) & 3);
    wr8(M7Y, rd8(world_y));
    wr8(M7Y, rd8(world_y + 1) & 3);
    clear8(blank_wanted, 1);
}

/*
 * @routine C0:8A4B FlightHorizonInterrupt
 * WHAT IT DOES: The line interrupt while flying: from here down the screen is ground.
 * HOW: Seen from above the whole screen is ground and nothing is done. Otherwise
 * the screen's mode changes to the turned layer, with the scroll across kept at
 * $3A from the frame before. Reached through the far jump at $0104.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightHorizonInterrupt(void)
{
    (void)rd8(TIMEUP);
    if (rd8(flight_view) & 0x80) {
        return;
    }
    u8 low = rd8(event_object);
    u8 high = rd8(event_object + 1);
    wr8(BGMODE, 7);
    wr8(BG1HOFS, low);
    wr8(BG1HOFS, high);
}

/*
 * @routine C0:8A79 FlightSendColours
 * WHAT IT DOES: Makes the flight flash from time to time, and switches the window for the
 * shadow on when its table is ready.
 * HOW: With bit 6 of $E3, in the first half of every 512 frames, the colours are
 * sent again each frame: from $7E:DE00, or from $0600 whenever bit 1 or 5 of the
 * frame count is set. At $2D an odd number says that the window's table is
 * ready: channel 7 is set up from eight bytes in ROM to change the window from
 * line to line, and the number goes up by one. If no new table has come by the
 * next time the window is switched off.
 * WAITS: no.
 * Entry: a not used. Exit: nothing.
 */
void FlightSendColours(u8 a)
{
    (void)a;
    if ((rd8(flight_kind) & 0x40) && !(rd8(frame_counter + 1) & 1)) {
        u8 frame = rd8(frame_counter);
        if (!(frame & 0x80)) {
            if (frame & 0x22) {
                wr8(A1B7, 0x00);
                wr16(A1T7L, 0x0600);
            } else {
                wr8(A1B7, 0x7E);
                wr16(A1T7L, 0xDE00);
            }
            wr8(CGADD, 0);
            wr16(DMAP7, 0x2200);
            wr16(DAS7L, 0x0200);
            wr8(MDMAEN, CHANNEL_7);
        }
    }

    u8 window = rd8(flight_window_state);
    if (window & 1) {
        wr8(W12SEL, 0x02);
        wr8(TMW, 0x01);
        inc8(flight_window_state);
        set8(line_effect_channels, CHANNEL_7);
        for (u32 i = 0; i < 8; i++) {
            wr8(DMAP7 + i, rd8(flight_window_channel + i));
        }
        return;
    }
    if (window != 0) {
        wr8(flight_window_state, 0);
        wr8(W12SEL, 0);
    }
    clear8(line_effect_channels, CHANNEL_7);
}
