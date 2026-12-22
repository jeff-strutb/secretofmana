/* The flight: the ground, turned, scaled and laid flat for every line of the screen. */
#include "som.h"

/* Bits of $4C, read together with $4B as one word. */
enum {
    COSINE_NEGATIVE = 0x8000,
    SINE_POSITIVE = 0x4000
};

/* The hardware's product of scale and factor, made ready for the matrix. */
static u16 matrix_number(u16 product, bool *carry)
{
    *carry = product >> 5 & 1;
    return product >> 6;
}

/*
 * One line of the ground: the row of the map it shows, and the four numbers of
 * the matrix for it. The carry that comes in is added to the row and the one
 * that goes out is the last bit shifted out of the second product.
 */
static bool ground_line(u32 rows, u32 cosines, u32 sines, u32 sines_negated, bool carry)
{
    u16 step = rd16(scratch_e);
    wr16(scratch_g, add16(step, rd16(scratch_g), &carry));
    if (carry) {
        inc16(scratch_i);
    }
    wr16(rows, rd16(scratch_h));

    wr8(WRMPYA, rd8(RDDIVL));
    wr8(WRMPYB, rd8(flight_flat_cosine));
    inc16(scratch_a);
    u8 sine = rd8(flight_flat_sine);
    u16 product = rd16(RDMPYL);
    wr8(WRMPYB, sine);
    u16 number = matrix_number(product, &carry);
    if (rd16(unread_before_flight_signs) & COSINE_NEGATIVE) {
        number ^= 0xFFFF;
    }
    wr16(cosines, number);

    product = rd16(RDMPYL);
    wr8(WRDIVB, rd8(scratch_a));
    number = matrix_number(product, &carry);
    if (rd16(unread_before_flight_signs) & SINE_POSITIVE) {
        wr16(sines, number);
        wr16(sines_negated, number ^ 0xFFFF);
    } else {
        wr16(sines_negated, number);
        wr16(sines, number ^ 0xFFFF);
    }
    return carry;
}

/*
 * @routine C0:908B FlightMakeGround
 * WHAT IT DOES: Works out how the ground lies on the screen for this frame of the
 * flight: seen from the creature's height and in its direction, line by line.
 * HOW: The heading at $F6 gives the sines. Seen from straight above (bit 7 of
 * $F2) one matrix does for the whole screen. Otherwise the height at $F8
 * decides how fast the rows of the map go by: $0F00 divided by a quarter of
 * the height is the step from line to line, kept at $04, and the row itself is
 * counted from the place at $FC in three bytes at $06. The scale of a line is
 * a quarter of the height, times 256, divided by a number that grows by one
 * each line, so the first division is started here. There are two sets of tables; bit
 * 2 of $60 tells which one the screen is showing, and the other one is filled.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightMakeGround(void)
{
    FlightHeadingSines(rd16(flight_heading));
    (void)FlightHeadingSigns();
    if (rd8(flight_view) & 0x80) {
        FlightMakeGroundFromAbove();
        return;
    }
    wr8(WRDIVL, 0);
    wr8(WRDIVH, 0x0F);
    wr8(WRDIVB, rd8(flight_height) >> 2);
    wr8(scratch_g, 0);
    bool carry = true;
    wr8(scratch_h, sub8(rd8(world_y), 0x28, &carry));
    wr8(scratch_i, sub8(rd8(world_y + 1) & 3, 1, &carry));
    wr8(scratch_e, rd8(RDDIVL));
    wr8(scratch_f, rd8(RDDIVH));

    u8 height = rd8(flight_height) >> 2;
    wr8(WRDIVL, 0);
    wr8(WRDIVH, height);
    u8 divisor = (u8)(height + 1);
    wr8(scratch_a, divisor);
    wr8(WRDIVB, divisor);
    carry = divisor >= 0x18;
    wr8(work_a, carry ? (u8)(divisor - 0x18) : 0);
    if (rd8(flight_ground_ready) & 4) {
        FlightFillGroundFirst(2, carry);
        wr8(flight_ground_ready, 0x80);
    } else {
        FlightMakeGroundSecond(2, carry);
    }
}

/*
 * @routine C0:90FA FlightFillGroundFirst
 * WHAT IT DOES: Fills the first set of tables that lay the ground out line by line.
 * HOW: Rows of the map go to $1300, the matrix to $1000, $1100 and $1200, until
 * the offset wraps at 256; then the last lines go to tables of their own at
 * $0CC0 and $0C00 to $0C80, up to the offset at $10 but at least one. Each
 * line uses the division started by the line before it. The carry is never
 * cleared before the row is moved on, so a bit of the last product now and
 * then adds a 256th of a row.
 * WAITS: no.
 * Entry: x the offset of the first line, 2; c the carry added to the first row.
 * Exit: nothing.
 */
void FlightFillGroundFirst(u8 x, bool c)
{
    u8 line = x;
    bool carry = c;

    wr16(ground_rows, rd16(scratch_h));
    do {
        carry = ground_line(ground_rows + line, ground_cosines + line, ground_sines + line, ground_sines_negated + line, carry);
        line += 2;
    } while (line != 0);
    do {
        carry = ground_line(ground_rows_low + line, hero_body_tile_lists + line, ground_sines_low + line, ground_sines_negated_low + line, carry);
        line += 2;
        carry = line >= rd8(work_a);
    } while (!carry);
}

/*
 * @routine C0:91C7 FlightMakeGroundSecond
 * WHAT IT DOES: Fills the second set of ground tables and has them shown.
 * HOW: Bit 7 of $60 tells the vertical blank that a set is ready, bit 2 that it
 * is the second one.
 * WAITS: no.
 * Entry: x the offset of the first line; c the carry added to the first row.
 * Exit: nothing.
 */
void FlightMakeGroundSecond(u8 x, bool c)
{
    FlightFillGroundSecond(x, c);
    wr8(flight_ground_ready, 0x84);
}

/*
 * @routine C0:91CF FlightFillGroundSecond
 * WHAT IT DOES: Fills the second set of tables that lay the ground out line by line.
 * HOW: As for the first set, with the rows at $1700, the matrix at $1400, $1500
 * and $1600, and the last lines at $0DC0 and $0D00 to $0D80.
 * WAITS: no.
 * Entry: x the offset of the first line, 2; c the carry added to the first row.
 * Exit: nothing.
 */
void FlightFillGroundSecond(u8 x, bool c)
{
    u8 line = x;
    bool carry = c;

    wr16(ground_rows_second, rd16(scratch_h));
    do {
        carry = ground_line(ground_rows_second + line, ground_cosines_second + line, ground_sines_second + line, ground_sines_negated_second + line, carry);
        line += 2;
    } while (line != 0);
    do {
        carry = ground_line(ground_rows_low_second + line, ground_cosines_low_second + line, ground_sines_low_second + line, ground_sines_negated_low_second + line, carry);
        line += 2;
        carry = line >= rd8(work_a);
    } while (!carry);
}

/* A signed number and a half of it more, rounded up. */
static void half_as_much_again(u32 at)
{
    u16 number = rd16(at);
    bool carry = number & 1;
    u16 half = (u16)(number >> 1 | (number & 0x8000));
    wr16(at, add16(half, rd16(at), &carry));
}

/*
 * @routine C0:929C FlightMakeGroundFromAbove
 * WHAT IT DOES: Works out the matrix for a ground seen from straight above.
 * HOW: The scale is $90, and the result made half as large again, when the
 * heroes fly without the creature. Otherwise it is the height plus 4, and while
 * the view swings round (the low six bits of $FE count it) it follows the
 * count: all of it with bit 6 of $FE, three eighths of it and a bit without.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightMakeGroundFromAbove(void)
{
    wr8(scratch_a, 0);
    wr8(scratch_b, 0);
    if (rd8(second_x_tile_or_flight_show) != 0 && !(rd8(flight_kind) & 6)) {
        FlightScaleMatrix(rd8(map_pictures_state_or_scale));
        half_as_much_again(flight_matrix_cosine);
        half_as_much_again(flight_matrix_sine);
        return;
    }
    u8 count = rd8(flight_spin) & 0x3F;
    if (count == 0) {
        FlightScaleMatrix((u8)(rd8(flight_height) + 4));
        return;
    }
    u8 scale = count ^ 0x3F;
    if (!(rd8(flight_spin) & 0x40)) {
        scale >>= 2;
        wr8(scratch_c, scale);
        scale = (u8)((scale >> 1) + rd8(scratch_c) + 1);
    }
    FlightScaleMatrix(scale);
}

/*
 * @routine C0:92E8 FlightScaleMatrix
 * WHAT IT DOES: Makes the two numbers of a matrix that turns and scales the whole
 * ground, at $36 (cosine) and $38 (sine).
 * HOW: Each is the scale times a number of the sine table, whose 1 is $0100 and
 * would not fit the multiplier: its high byte adds the scale once more. The
 * signs are the two bits at $4C. The second factor is written while the first
 * product is still being used, which saves writing the scale again.
 * WAITS: no.
 * Entry: a the scale in the low byte, a high byte that is added to the cosine
 * (always 0), and 0 in the word at $00. Exit: nothing.
 */
void FlightScaleMatrix(u16 a)
{
    u8 scale = LO(a);

    wr8(WRMPYA, scale);
    wr8(WRMPYB, rd8(flight_cosine));
    if (rd8(flight_cosine + 1) != 0) {
        wr8(scratch_a, scale);
    }
    u16 number = W(HI(a), rd8(RDMPYH));
    wr8(WRMPYB, rd8(flight_sine));
    number += rd16(scratch_a);
    if (rd16(unread_before_flight_signs) & COSINE_NEGATIVE) {
        number = (u16)-number;
    }
    wr16(flight_matrix_cosine, (u16)(number << 1));

    wr8(scratch_a, 0);
    if (rd8(flight_sine + 1) != 0) {
        wr8(scratch_a, scale);
    }
    number = rd8(RDMPYH);
    number += rd16(scratch_a);
    if (!(rd16(unread_before_flight_signs) & SINE_POSITIVE)) {
        number = (u16)-number;
    }
    wr16(flight_matrix_sine, (u16)(number << 1));
    wr8(flight_ground_ready, 0x80);
}

/*
 * @routine C0:9332 FlightHeadingSigns
 * WHAT IT DOES: Sets the signs of sine and cosine for the quarter of the circle the
 * flight heads into.
 * HOW: The quarter is in the two low bits of $01, the high byte of the heading; the
 * byte is shifted right once on the way. In $4C bit 7 stands for a negative
 * cosine and bit 6 for a positive sine; $4D gets another pair for each quarter.
 * WAITS: no.
 * Entry: nothing. Exit: a the byte written to $4D.
 */
u8 FlightHeadingSigns(void)
{
    bool second_half = rd8(scratch_b) & 2;
    u8 quarter = rd8(scratch_b);
    bool odd = quarter & 1;
    wr8(scratch_b, quarter >> 1);

    u8 signs, others;
    if (second_half) {
        signs = odd ? 0x00 : 0x80;
        others = odd ? 0x40 : 0xC0;
    } else {
        signs = odd ? 0xC0 : 0x40;
        others = odd ? 0x80 : 0x00;
    }
    wr8(flight_signs, signs);
    wr8(event_field_first, others);
    return others;
}

/* Reads one sine and keeps it; gives five eighths of it. */
static u8 keep_sine(u32 at, u16 offset)
{
    u16 sine = rd16(quarter_sine + offset);
    wr16(at, sine);
    bool carry = sine >> 1 & 1;
    return LO(add16(sine >> 2, rd16(at), &carry) >> 1);
}

/*
 * @routine C0:9368 FlightHeadingSines
 * WHAT IT DOES: Looks up sine and cosine of the heading.
 * HOW: The table holds a quarter of the circle in 256 steps, $0100 standing for
 * 1; the cosine is read from its other end, and in every second quarter the
 * two change places. The full numbers go to $30 and $32, five eighths of them,
 * for the ground laid flat, to $34 and $35.
 * WAITS: no.
 * Entry: a the heading, 0 to $3FF for the full circle. Exit: nothing.
 */
void FlightHeadingSines(u16 a)
{
    wr16(scratch_a, a);
    u16 sine_at = (u16)(LO(a) * 2);
    u16 cosine_at = (u16)((sine_at ^ 0x1FE) + 2);
    if (rd16(scratch_a) & 0x100) {
        u16 other = sine_at;
        sine_at = cosine_at;
        cosine_at = other;
    }
    u8 flat_sine = keep_sine(flight_sine, sine_at);
    u8 flat_cosine = keep_sine(flight_cosine, cosine_at);
    wr8(flight_flat_sine, flat_sine);
    wr8(flight_flat_cosine, flat_cosine);
}
