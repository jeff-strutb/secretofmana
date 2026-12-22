/* Numbers over the heads of objects: their digits, their tiles and their colours. */
#include "som.h"

enum {
    FIRST_ENEMY = 0x600,
    NO_DIGIT = 0xCB00           /* address of empty tiles in work RAM; as a digit it is negative */
};

/* A sum and whether it overflowed as a signed number, for callers who look at that flag. */
struct sum { u16 a; bool v; };

static struct sum sum_of(u16 a, u16 b)
{
    u16 r = (u16)(a + b);
    struct sum s = { r, (~(a ^ b) & (a ^ r) & 0x8000) != 0 };
    return s;
}

/*
 * @routine C1:810E EffectNumberStart
 * WHAT IT DOES: Puts a number over an object's head.
 * HOW: Only when no effect or another number is running ($E060 is 0 or $40). In the first case the tiles
 * of the digits are opened out first. Then the colours, three pieces of 16 by 16 dots beside each
 * other ($E0D0 on: x, y, tile), the start of the swing (height $28, pace 8) and the list of tiles of the
 * three digits are made. For a hero the health on the screen is written anew.
 * WAITS: for a hero until the vertical blank interrupt has cleared bit 1 of $EC.
 * Entry: the high byte of a, the object's record, y, the overflow flag; the number at $1E.
 * Exit: junk in a and y, the record, the overflow flag of the last sum.
 */
struct r_a16_x16_y16_v EffectNumberStart(u16 a, u16 who, u16 y, bool v)
{
    enum { NUMBER = 0x40, PIECES = 3, PRIORITY = 0x3000 };
    struct r_a16_x16_y16_v end = { a, who, y, v };

    wr16(object_now, who);
    u8 effect = rd8(object_effect + who);
    if (effect != 0 && effect != NUMBER) {
        end.a = W(HI(a), effect);
        return end;
    }
    if (effect == 0) {
        EffectPictureDigits(who);
    }
    (void)EffectColoursOfEffect();
    who = rd16(object_now);
    wr8(object_held_pieces + who, PIECES);
    wr8(object_effect + who, NUMBER);

    u16 tile = rd16(object_body_list_made + 2 + who) & PRIORITY;
    tile |= rd16(object_held_tile + who);
    wr16(object_held_list_made + 2 + who, tile);
    tile += 2;
    wr16(object_held_list_made + 6 + who, tile);
    tile += 2;
    if (tile & 0x10) {
        tile += 0x10;           /* past the lower halves of the row before */
    }
    wr16(object_held_list_made + 10 + who, tile);
    wr16(object_held_list_made + who, 0x00F4);
    wr16(object_held_list_made + 4 + who, 0x00FC);
    wr16(object_held_list_made + 8 + who, 0x0004);
    wr16(object_free_x + who, 0);
    wr16(object_free_y + who, rd16(object_height + who) & 0x7F);
    wr16(object_free_speed_x + who, 0x2808);
    wr16(object_free_pause + who, 0);

    struct r_a16_y16_v listed = EffectNumberList(who);
    if (who < FIRST_ENEMY) {
        listed = ScreenHealthShow(listed.a, listed.y);
    }
    end.a = listed.a;
    end.x = rd16(object_now);
    end.y = listed.y;
    end.v = listed.v;
    return end;
}

/* The tiles of one digit into its place of the list: two tiles one under the
   other, 64 bytes a digit, or a single one, 32 bytes a digit. No digit leaves
   the place empty. */
static void put_digit(u32 digit_at, u32 place, bool tall, struct sum *last)
{
    u16 digit = rd16(digit_at);

    if (digit & 0x8000) {
        last->a = digit;
        return;
    }
    digit = (u16)(digit << (tall ? 6 : 5));
    *last = sum_of(digit, rd16(scratch_i));
    wr16(place, last->a);
    if (tall) {
        *last = sum_of(last->a, 0x20);
        wr16(place + 4, last->a);
    }
}

/*
 * @routine C1:8425 EffectNumberList
 * WHAT IT DOES: Lists the tiles of a number for sending to video memory.
 * HOW: Takes the number apart, empties the list and writes the digits' addresses, hundreds first. The
 * tiles lie in work RAM at $2800 plus eight times the record's offset, in three sets: the first, 64
 * bytes a digit, for 200 and more; one $280 further for 50 to 199; one $500 further with small digits, 32
 * bytes each, for less than 50. The signed overflow of the last sum goes back because callers hand it on.
 * WAITS: no.
 * Entry: the object's record; the number at $1E. Exit: the last value in a, the list's address, the flag.
 */
struct r_a16_y16_v EffectNumberList(u16 who)
{
    enum { SMALL_BELOW = 50, BIG_FROM = 200 };

    EffectNumberDigits(who);
    u16 list = EffectTilesEmpty(who);
    struct sum last = sum_of((u16)(who << 3), 0x2800);
    wr16(scratch_i, last.a);

    u16 number = rd16(work_o);
    bool tall = number >= SMALL_BELOW;
    if (!tall) {
        last = sum_of(rd16(scratch_i), 0x500);
        wr16(scratch_i, last.a);
    } else if (number < BIG_FROM) {
        last = sum_of(rd16(scratch_i), 0x280);
        wr16(scratch_i, last.a);
    }
    put_digit(scratch_e, scratch_a + list, tall, &last);
    put_digit(scratch_c, scratch_i + list, tall, &last);
    put_digit(scratch_a, work_a + list, tall, &last);

    struct r_a16_y16_v end = { last.a, list, last.v };
    return end;
}

/*
 * @routine C1:84C9 EffectNumberDigits
 * WHAT IT DOES: Takes a number apart into up to three digits.
 * HOW: Divides by ten with the hardware. $00 gets the units, $02 the tens, $04 the hundreds; a digit that
 * is not there is $CB00. One digit alone goes to the middle place, and two digits are moved half
 * a digit to the left. A number over 999 has a wrong first digit.
 * WAITS: no.
 * Entry: the object's record; the number at $1E. Exit: nothing.
 */
void EffectNumberDigits(u16 who)
{
    wr16(scratch_c, NO_DIGIT);
    wr16(scratch_e, NO_DIGIT);
    wr16(WRDIVL, rd16(work_o));
    wr8(scratch_a, EffectNumberDivide());
    wr8(scratch_b, 0);
    u8 rest = rd8(RDDIVL);
    if (rest == 0) {
        EffectNumberOneDigit();
        return;
    }
    wr8(scratch_c, EffectNumberDivideByte(rest));
    wr8(scratch_d, 0);
    rest = rd8(RDDIVL);
    if (rest == 0) {
        EffectNumberTwoDigits(who);
        return;
    }
    wr8(scratch_e, rest);
    wr8(scratch_f, 0);
}

/*
 * @routine C1:84F9 EffectNumberDivideByte
 * WHAT IT DOES: Divides a byte by ten.
 * HOW: Hands it to the divider with a high byte of 0 and goes on in EffectNumberDivide.
 * WAITS: no.
 * Entry: the byte. Exit: the remainder; the quotient is in the divider.
 */
u8 EffectNumberDivideByte(u8 number)
{
    wr8(WRDIVL, number);
    wr8(WRDIVH, 0);
    return EffectNumberDivide();
}

/*
 * @routine C1:8503 EffectNumberDivide
 * WHAT IT DOES: Divides what is in the divider by ten.
 * HOW: Writes the divisor and gives the hardware its sixteen cycles.
 * WAITS: no.
 * Entry: the number in WRDIVL and WRDIVH. Exit: the remainder; the quotient is in RDDIVL.
 */
u8 EffectNumberDivide(void)
{
    wr8(WRDIVB, 10);
    return rd8(RDMPYL);
}

/*
 * @routine C1:8516 EffectNumberOneDigit
 * WHAT IT DOES: Puts the only digit of a number into the middle place.
 * HOW: The units go to the place of the tens and leave their own empty.
 * WAITS: no.
 * Entry: the digit at $00. Exit: nothing.
 */
void EffectNumberOneDigit(void)
{
    wr16(scratch_c, rd16(scratch_a));
    wr16(scratch_a, NO_DIGIT);
}

/*
 * @routine C1:8522 EffectNumberTwoDigits
 * WHAT IT DOES: Centres a number of two digits.
 * HOW: Moves the effect 4 dots to the left.
 * WAITS: no.
 * Entry: the object's record. Exit: nothing.
 */
void EffectNumberTwoDigits(u16 who)
{
    wr16(object_free_x + who, 0xFFFC);
}

/*
 * @routine C1:852B EffectTilesEmpty
 * WHAT IT DOES: Fills an object's list of tiles for held things and effects with empty tiles.
 * HOW: Sixteen words of $CB00, one after the other.
 * WAITS: no.
 * Entry: the object's record. Exit: the list's address.
 */
u16 EffectTilesEmpty(u16 who)
{
    u16 list = rd16(object_held_tiles + who);

    for (u16 i = 0; i < 32; i += 2) {
        wr16(scratch_a + list + i, NO_DIGIT);
    }
    return list;
}

/*
 * @routine C1:8564 EffectNumberColours
 * WHAT IT DOES: Picks this frame's colours of a number.
 * HOW: Each number has eight rows of colours, $E04F being the first and the low bits choosing. In the
 * first, slowest swings it is row 0 as a swing sets out, row 1 in the middle and row 2 from phase $80 on;
 * later it is row 1. At rest it is row 1 as well until the time is under $A0, then rows 3 to 7 follow, one
 * for every $20 of it.
 * WAITS: no.
 * Entry: the object's record. Exit: y as EffectColoursLoad leaves it.
 */
u16 EffectNumberColours(u16 who)
{
    u8 time = rd8(object_free_pause_left + who);
    u8 row = 1;

    if (time == 0) {
        if (rd8(object_free_speed_x + who) == 8) {
            u8 phase = rd8(object_free_pause + who);
            if (phase >= 0x80) {
                row = 2;
            } else if (phase < 0x30) {
                row = 0;
            }
        }
    } else if (time < 0xE0) {
        u8 late = (time >> 5) ^ 7;
        if (late >= 3) {
            row = late;
        }
    }
    row |= rd8(object_effect_colours + who);
    return EffectColoursLoad(row, who).y;
}
