/* The world shown as a globe, which can be turned and travelled round. */
#include "som.h"

/* New presses at $CC. */
enum { PRESS_B = 0x08, PRESS_R = 0x10 };
/* Buttons held, at $43. */
enum { HELD_ACROSS = 0x03, HELD_DOWN = 0x04, HELD_UP_DOWN = 0x0C };

enum {
    NO_FIELD = 0xC0,            /* tile of the space round the globe */
    TABLE_BANK = 0x7F,
    TABLES = 0x5100,            /* the rows' lists of longitudes, in bank 7F */
    ROW_UNPACKED = 0xFE00       /* one row of the world, in bank 7F */
};

/* Clears bits of a place and tells whether any of them was set. */
static bool take_bits(u32 at, u8 bits)
{
    u8 value = rd8(at);
    wr8(at, (u8)(value & ~bits));
    return (value & bits) != 0;
}

/* A register whose two halves are written one after the other to one place. */
static void write_twice(u32 port, u8 low, u8 high)
{
    wr8(port, low);
    wr8(port, high);
}

/* The jump of the vertical blank interrupt, as it was before the globe. */
static void restore_blank_jump(u8 third, u8 second, u8 first)
{
    wr8(vertical_blank_jump + 2, third);
    wr8(vertical_blank_jump + 1, second);
    wr8(vertical_blank_jump, first);
}

/*
 * @routine C0:A5CC MapGlobeShow
 * WHAT IT DOES: Shows the world as a globe until the player leaves it.
 * HOW: The first three bytes of the jump at $0100, which the vertical blank
 * interrupt goes through, are kept and put back at the end. The place of the
 * flight, an eighth of $FA and $FC, is the field in the middle. The first
 * picture is made before the interrupts start.
 * WAITS: as the globe's loop does.
 * Entry: nothing. Exit: nothing.
 */
void MapGlobeShow(void)
{
    ScreenSwitchOff();
    u8 first = rd8(vertical_blank_jump);
    u8 second = rd8(vertical_blank_jump + 1);
    u8 third = rd8(vertical_blank_jump + 2);
    MapGlobeSetUp();
    MapWorldMarksSetUp();
    MapWorldCopyUnpacker();
    MapGlobeMakeRows();

    wr16(scratch_i, rd16(world_x) >> 3);
    wr16(scratch_k, rd16(world_y) >> 3);
    wr16(work_o, 0);
    MapGlobeSetBlank();
    wr16(scratch_o, 0);
    wr16(scratch_m, 1);
    MapGlobeClear();
    MapGlobeDraw();
    MapGlobeRun(third, second, first);
}

/*
 * @routine C0:A615 MapGlobeClear
 * WHAT IT DOES: Empties the picture of the globe and sets its first turn.
 * HOW: The picture is 128 rows of 128 tile numbers at $7F:0000; tile $C0 is
 * empty. $1E keeps the interrupt from using the matrix until the picture is
 * made.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapGlobeClear(void)
{
    inc8(work_o);
    wr8(WMADDL, 0);
    wr8(WMADDM, 0);
    wr8(WMADDH, 1);
    for (int left = 128 * 128; left != 0; left--) {
        wr8(WMDATA, NO_FIELD);
    }
    MapGlobeTurn();
}

/*
 * @routine C0:A638 MapGlobeSetBlank
 * WHAT IT DOES: Sends the vertical blank interrupt to the globe's own handler.
 * HOW: Copies a jump of four bytes to $0100, the last byte first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapGlobeSetBlank(void)
{
    for (int i = 3; i >= 0; i--) {
        wr8(vertical_blank_jump + (u32)i, rd8(globe_blank_jump + (u32)i));
    }
}

/*
 * @routine C0:A64A MapGlobeVerticalBlank
 * WHAT IT DOES: The globe's vertical blank: counts the frame, sends the marker's
 * sprites, then does one step of a fade or sends a third of a new picture, and
 * sets the matrix.
 * HOW: Fades ($0C) begin only when a picture has been shown ($0D). While one runs no
 * new picture is sent. $0E counts the thirds from 1 to 3 and back to 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapGlobeVerticalBlank(void)
{
    (void)rd8(RDNMI);
    MapWorldFrameMiddle(inc16(frame_counter));

    u8 fade = 0;
    if (rd8(scratch_n) != 0) {
        fade = rd8(scratch_m);
    }
    if (fade != 0) {
        MapGlobeFade(fade);
    } else {
        u8 part = rd8(scratch_o);
        if (part != 0) {
            wr8(scratch_o, (part + 1) & 3);
            MapGlobeSendPart(part);
        }
    }
    MapGlobeSetMatrix();
}

/*
 * @routine C0:A691 MapGlobeSetMatrix
 * WHAT IT DOES: Turns the picture of the globe to the heading.
 * HOW: The cosine at $36 is the first and last number of the matrix, the sine at $38
 * the second and, with the other sign, the third. Nothing happens while a picture
 * is being sent ($0E), before the first one ($0D) or while one is made ($1E).
 * $1F is emptied, so that the heading may change again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapGlobeSetMatrix(void)
{
    if (rd8(scratch_o) != 0) {
        return;
    }
    if (rd8(scratch_n) == 0) {
        return;
    }
    if (rd8(work_o) != 0) {
        return;
    }
    wr8(work_p, 0);

    wr8(M7A, rd8(flight_matrix_cosine));
    wr8(M7A, rd8(flight_matrix_cosine + 1));
    wr8(M7D, rd8(flight_matrix_cosine));
    wr8(M7D, rd8(flight_matrix_cosine + 1));
    wr8(M7B, rd8(flight_matrix_sine));
    wr8(M7B, rd8(flight_matrix_sine + 1));

    bool carry = false;
    u8 low = (u8)~rd8(flight_matrix_sine);
    wr8(M7C, add8(low, 1, &carry));
    u8 high = (u8)~rd8(flight_matrix_sine + 1);
    wr8(M7C, add8(high, 0, &carry));
}

/*
 * @routine C0:A6D4 MapGlobeFade
 * WHAT IT DOES: One step of the globe's fading in or out.
 * HOW: The count at $0C goes up by 1 a frame. From 1 to $3F it brightens, from $80 to
 * $FF it darkens; at the end it is 0. The brightness is a quarter of the count, or of
 * its complement, and is left alone where that would be 16 or more.
 * WAITS: no.
 * Entry: a the count before the step. Exit: nothing.
 */
void MapGlobeFade(u8 a)
{
    enum { DARKENS = 0x80, STEPS = 0x40 };

    u8 next = (u8)(a + 1);
    if (a & DARKENS) {
        wr8(scratch_m, next);
        if (next == 0) {
            return;
        }
    } else {
        wr8(scratch_m, next & (STEPS - 1));
    }
    u8 light = (a & DARKENS) ? (u8)~a : a;
    if (light < STEPS) {
        wr8(INIDISP, light >> 2);
    }
}

/*
 * @routine C0:A6F5 MapGlobeSendPart
 * WHAT IT DOES: Sends a third of the globe's picture to video memory.
 * HOW: Only the low bytes, the tile numbers, are written, $1556 of them each time; the
 * place in bank 7F and in video memory is the same number. With the last third the
 * line effects are stopped and $0D says that there is a picture.
 * WAITS: no.
 * Entry: y the third, 1 to 3. Exit: nothing.
 */
void MapGlobeSendPart(u8 y)
{
    wr8(VMAIN, 0);
    wr8(A1B7, 0x7F);
    wr16(DMAP7, 0x1800);
    wr16(DAS7L, 0x1556);

    u16 from;
    if (y == 1) {
        from = 0x0000;
    } else if (y == 2) {
        from = 0x1555;
    } else {
        from = 0x2AAA;
        wr8(HDMAEN, 0);
        wr8(scratch_n, 1);
    }
    wr16(A1T7L, from);
    wr16(VMADDL, from);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C0:A733 MapGlobeRun
 * WHAT IT DOES: The globe's loop: moves it by the pad until the player leaves it or asks for
 * the flat map.
 * HOW: After each move a new picture is made, and the next move waits until it has been
 * sent. In a frame without a move only bit 0 of the frame counter is waited for. At
 * the end the jump of the interrupt is put back.
 * WAITS: for a whole vertical blank at the start; for the interrupt to send the picture
 * and end the fade ($0E and $0C), and for the frame counter $F4.
 * Entry: s1, s2 and s3 the third, second and first byte of the jump that was at $0100.
 * Exit: nothing.
 */
void MapGlobeRun(u8 s1, u8 s2, u8 s3)
{
    while (!(rd8(RDNMI) & 0x80)) {
    }
    while (rd8(RDNMI) & 0x80) {
    }
    wr8(NMITIMEN, 0x81);

    struct r_a8_c moved;
    for (;;) {
        while (rd8(scratch_o) != 0 || rd8(scratch_m) != 0) {
        }
        moved = MapGlobeSteer();
        while (!moved.c && moved.a == 0) {
            u8 half = rd8(frame_counter) & 1;
            while ((rd8(frame_counter) & 1) == half) {
            }
            moved = MapGlobeSteer();
        }
        if (moved.c) {
            break;
        }
        MapGlobeDraw();
    }

    restore_blank_jump(s1, s2, s3);
    if (moved.a != 0) {
        MapFlatShow();
    }
}

/*
 * @routine C0:A7D8 MapGlobeSteer
 * WHAT IT DOES: Reads the pad for the globe: R asks for the flat map, B leaves, left and right
 * turn, up and down travel along the heading.
 * HOW: The heading turns at most once between two uses of the matrix ($1F). A step
 * is the flight's own, with a divisor of 11: down adds it to the place at $08 and $0A, up
 * takes it away.
 * WAITS: as reading the pads does.
 * Entry: nothing. Exit: c set to end the globe, with a 1 for the flat map and 0 to leave;
 * c clear with a 1 when the place has changed, 0 when not.
 */
struct r_a8_c MapGlobeSteer(void)
{
    FlightReadPads();
    if (take_bits(pads_pressed, PRESS_R)) {
        return (struct r_a8_c){ 1, true };
    }
    if (take_bits(pads_pressed, PRESS_B)) {
        return (struct r_a8_c){ 0, true };
    }

    if (rd8(pads_held + 1) & HELD_ACROSS) {
        if (rd8(work_p) == 0) {
            inc8(work_p);
            FlightTurnByPad();
            MapGlobeTurn();
        }
    }
    if ((rd8(pads_held + 1) & HELD_UP_DOWN) == 0) {
        return (struct r_a8_c){ 0, false };
    }

    wr8(flight_slowness_or_shake_x, 11);
    FlightSplitSpeed();
    bool down = (rd8(pads_held + 1) & HELD_DOWN) != 0;
    u16 place = rd16(scratch_k);
    u16 step = rd16(flight_step_y);
    wr16(scratch_k, (u16)(down ? place + step : place - step));
    place = rd16(scratch_i);
    step = rd16(flight_step_x);
    wr16(scratch_i, (u16)(down ? place + step : place - step));
    return (struct r_a8_c){ 1, false };
}

/*
 * @routine C0:A841 MapGlobeSetUp
 * WHAT IT DOES: Sets the screen up for the globe: one turning layer whose tiles are plain
 * squares, one colour for each kind of field.
 * HOW: Colours come straight from the dots (direct colour), so a field's tile is its
 * colour byte out of C6:4780 64 times. Tile $C0 is empty. $0001 to $00CE are cleared.
 * Tables for effects by the line are laid out at $1080 to $122F and $1100 to $11FF and
 * channel 4 is made ready for the fixed colour; nothing seen here switches it on. The first
 * two are copied word by word at every byte, so each byte is written twice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapGlobeSetUp(void)
{
    enum { DOTS = 64, KINDS = 0xC0, CLEAR_TO = 0xCE };

    write_twice(M7A, 0, 6);
    write_twice(M7B, 0, 0);
    write_twice(M7C, 0, 0);
    write_twice(M7D, 0, 8);
    wr8(M7SEL, 0x80);
    wr8(CGWSEL, 0x01);
    wr8(TM, 0x11);
    wr8(VMAIN, 0x80);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0);
    for (u8 i = CLEAR_TO; i != 0; i--) {
        wr8(DP(scratch_a, i), 0);
    }

    for (u32 kind = 0; kind < KINDS; kind++) {
        u8 colour = rd8(field_colours + kind);
        for (int dot = 0; dot < DOTS; dot++) {
            wr8(VMDATAH, colour);
        }
    }
    for (int dot = 0; dot < DOTS; dot++) {
        wr8(VMDATAH, 0);
    }

    wr8(CGADD, 0xF1);
    write_twice(CGDATA, 0xFF, 0xFF);
    wr8(CGADD, 0);
    write_twice(CGDATA, 0, 0);
    write_twice(M7X, 0, 2);
    write_twice(M7Y, 0, 2);
    wr8(BGMODE, 7);
    wr8(CGADSUB, 0);
    write_twice(BG1HOFS, 0x80, 1);
    write_twice(BG1VOFS, 0x90, 1);

    for (u32 i = 0; i < 0x80; i += 2) {
        u16 size = (u16)(rd16(globe_line_sizes + i) << 3);
        wr16(ground_sines + 128 + i, size);
        wr16(ground_sines + (0x7E - i), size);
    }
    for (u32 i = 0; i < 0x30; i++) {
        wr16(ground_cosines + 128 + i, rd16(globe_line_lights + i));
        wr16(ground_sines_negated + i, rd16(globe_line_shades + i));
    }
    for (u32 i = 0; i < 8; i += 2) {
        wr16(DMAP4 + i, rd16(globe_line_channel + i));
    }
    wr8(CGADD, 0xB0);
    write_twice(CGDATA, 0, 0x70);
}

/* A number of the matrix times three and a half. */
static void enlarge(u32 at)
{
    u16 whole = rd16(at);
    u16 halved = rd16(at);
    wr16(at, (u16)(halved >> 1 | (whole & 0x8000)));
    wr16(at, (u16)(whole * 4 - rd16(at)));
}

/*
 * @routine C0:A9E1 MapGlobeTurn
 * WHAT IT DOES: Makes the matrix that turns the globe to the heading.
 * HOW: The flight's routines give sine and cosine at a scale of $FF; both are then
 * taken three and a half times, as four times less a half.
 * WAITS: no.
 * Entry: the heading at $F6. Exit: the matrix at $36 and $38.
 */
void MapGlobeTurn(void)
{
    FlightHeadingSines(rd16(flight_heading));
    (void)FlightHeadingSigns();
    wr8(scratch_a, 0);
    wr8(scratch_b, 0);
    FlightScaleMatrix(0x00FF);
    enlarge(flight_matrix_cosine);
    enlarge(flight_matrix_sine);
}

/*
 * @routine C0:AA14 MapGlobeDraw
 * WHAT IT DOES: Makes the picture of the globe as seen from above the place at $08 and $0A.
 * HOW: 128 rows of 128 tile numbers at $7F:0000. The table at C0:A798 gives for each row how
 * far north or south of the middle it lies; that row of the world is unpacked to
 * $7F:FE00. The row's list, made beforehand, says for each dot from the middle outwards
 * how far east or west it lies: first the left half is written, from the edge to the
 * middle, then the right half. $10 counts the rows in twos. At the end $0E asks for
 * the picture to be sent and $1E lets the matrix be used.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapGlobeDraw(void)
{
    enum { SOUTH = 0x80, WORLD = 0x1FF, MIDDLE = 64 };

    wr16(work_a, 0);
    wr16(work_c, 0);
    wr8(WMADDH, 1);
    do {
        u8 row = rd8(work_a);
        if (row & SOUTH) {
            row ^= 0xFE;
        }
        u16 away = rd8(globe_curve + ((u32)(row ^ 0x7E) >> 1));
        if (!(rd8(work_a) & SOUTH)) {
            away = (u16)-away;
        }
        u16 field_row = (u16)(away + rd16(scratch_k)) & WORLD;
        wr16(WMADDL, ROW_UNPACKED);
        MapWorldUnpackRowTo(field_row);

        wr16(scratch_c, rd16(globe_row_lists + row));
        wr16(scratch_a, rd16(globe_row_sizes + row));
        u16 to = (u16)((rd16(work_a) << 6) + MIDDLE);
        wr16(WMADDL, (u16)(to - rd16(scratch_a)));
        wr8(WMADDH, 1);

        u16 size = (u16)(rd16(scratch_a) << 1);
        wr16(scratch_e, size);
        u16 at = (u8)(size - 2);
        do {
            u16 middle = rd16(scratch_i);
            u16 field = (u16)(middle - rd16(AT(TABLE_BANK, rd16(scratch_c)) + at)) & WORLD;
            wr8(WMDATA, rd8(world_row + field));
            at -= 2;
        } while (!(at & 0x8000));
        at += 2;
        do {
            u16 east = rd16(AT(TABLE_BANK, rd16(scratch_c)) + at);
            u16 field = (u16)(east + rd16(scratch_i)) & WORLD;
            wr8(WMDATA, rd8(world_row + field));
            at += 2;
        } while (at < rd16(scratch_e));

        inc8(work_a);
    } while (inc8(work_a) != 0);
    inc8(scratch_o);
    wr8(work_o, 0);
}

/*
 * @routine C0:AAD2 MapGlobeMakeRows
 * WHAT IT DOES: Works out the shape of the globe: how wide each row is, and how far round the
 * world each of its dots lies.
 * HOW: For the 64 rows from the edge to the middle the angle at C0:AB73 gives a cosine, a
 * quarter of which is the half width (64 for the cosine 1). For each dot the share of
 * the width, in 64ths, is looked up at C0:A798. The lists of words stand one after another from
 * $7F:5100 on; where each starts is at $7F:5000 and its number of dots at $7F:5080, a word a row.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapGlobeMakeRows(void)
{
    enum { ROWS_DONE = 0x80, WIDEST = 64 };

    wr16(scratch_e, 0);
    wr16(scratch_i, TABLES);
    do {
        u8 step = rd8(scratch_f);
        u16 angle = rd8(globe_row_angles + ((u32)(step ^ 0x7E) >> 1));
        wr16(flight_cosine, rd16(quarter_sine + ((angle * 2u) ^ 0x1FE)));
        u8 width = WIDEST;
        if (rd8(flight_cosine + 1) == 0) {
            width = rd8(flight_cosine) >> 2;
        }
        wr8(scratch_h, width);

        u8 row = rd8(scratch_f);
        wr8(scratch_g, 0);
        wr16(globe_row_lists + row, rd16(scratch_i));
        wr16(globe_row_sizes + row, rd8(scratch_h));
        wr16(WMADDL, rd16(scratch_i));
        wr8(WMADDH, 1);

        u8 dot = 0;
        for (;;) {
            wr16(WRDIVL, (u16)(dot << 6));
            wr8(WRDIVB, rd8(scratch_h));
            dot++;
            if (dot >= rd8(scratch_h)) {
                break;
            }
            u8 share = rd8(RDDIVL);
            wr8(WMDATA, rd8(globe_curve + share));
            wr8(WMDATA, 0);
        }
        /* The dot at the edge has the last entry, whatever the width. */
        wr8(WMDATA, rd8(globe_curve + 0x3F));
        wr8(WMDATA, 0);

        u16 size = (u16)(rd8(scratch_h) * 2);
        wr16(scratch_i, (u16)(size + rd16(scratch_i)));
        inc8(scratch_f);
    } while (!(inc8(scratch_f) & ROWS_DONE));
}
