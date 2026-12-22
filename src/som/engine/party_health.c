/* The line at the bottom of the screen with each hero's hit points, and what is behind it. */
#include "som.h"

/* Tiles of the status line. */
enum { TILE_DIGIT_0 = 0x08, TILE_SLASH = 0x12, TILE_BLANK = 0x13 };

/* The status line's row in the map of the third background, and the length of a row. */
enum { LINE_VRAM = 0x5B00, LINE_CLEARED = 0x5B20, LINE_CELLS = 0x60, ROW_CELLS = 0x20 };

enum { HERO_1 = 0, HERO_2 = 0x200, HERO_3 = 0x400 };

/*
 * @routine C1:E2BC ScreenHealthClearUnled
 * WHAT IT DOES: Meant to clear the status line for heroes that no player leads. Nothing calls it.
 * HOW: Meant to look at each hero's record, but the loop never puts the raised offset back into the
 * index, so it looks at the first hero for ever; the second time round it does so in 16 bits. It also
 * runs with work RAM as its bank, where the registers the clearing writes to are not to be found.
 * WAITS: it never ends.
 * Entry: nothing. Exit: none.
 */
void ScreenHealthClearUnled(void)
{
    u8 state = rd8(object_state);
    if (state != 0 && !(state & 0x80)) {
        if (rd8(object_player) == 0) {
            ScreenHealthClearLine();
        }
    }
    for (;;) {
        u16 states = rd16(object_state);
        if (states != 0 && !(states & 0x8000)) {
            if (rd16(object_player) == 0) {
                ScreenHealthClearLine();
            }
        }
    }
}

/*
 * @routine C1:E2E5 ScreenHealthClearLine
 * WHAT IT DOES: Empties the status line in video memory.
 * HOW: Three rows of 32 cells of tile 0 from $5B20.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenHealthClearLine(void)
{
    wr8(VMAIN, 0x80);
    wr16(VMADDL, LINE_CLEARED);
    for (u16 left = LINE_CELLS; left != 0; left--) {
        wr16(VMDATAL, 0);
    }
}

/*
 * @routine C1:E2FE ScreenHealthResetGauges
 * WHAT IT DOES: Sets up the three heroes' entries of 16 bytes for the status line afresh.
 * HOW: Clears $30 bytes from the last down, one word at each byte, then gives every entry its first
 * tile and attributes ($2817).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenHealthResetGauges(void)
{
    for (int at = 0x2E; at >= 0; at--) {
        wr16(recharge_tiles + (u32)at, 0);
    }
    wr8(recharge_tiles + 6, 0x17);
    wr8(recharge_tiles + 22, 0x17);
    wr8(recharge_tiles + 38, 0x17);
    wr8(recharge_tiles + 7, 0x28);
    wr8(recharge_tiles + 23, 0x28);
    wr8(recharge_tiles + 39, 0x28);
}

/*
 * @routine C1:E326 ScreenHealthShow
 * WHAT IT DOES: Writes the hit points of the heroes on the screen at the next chance.
 * HOW: Waits for the vertical blank, then writes them.
 * WAITS: for the vertical blank.
 * Entry: a and y are only handed through. Exit: a and y as the writing left them, v its overflow.
 */
struct r_a16_y16_v ScreenHealthShow(u16 a, u16 y)
{
    bool v = ScreenAwaitBlank();
    return ScreenHealthWrite(a, y, v);
}

/*
 * @routine C1:E335 ScreenHealthWriteFar
 * WHAT IT DOES: Writes the hit points of the heroes. Nothing calls it.
 * HOW: A far door to the routine that follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenHealthWriteFar(void)
{
    (void)ScreenHealthWrite(0, 0, false);
}

/*
 * @routine C1:E339 ScreenHealthWrite
 * WHAT IT DOES: Writes "hit points / most hit points" for every hero that has a place in the status line.
 * HOW: Nothing happens before the first flag of the game is set. A hero's place is a byte in his entry,
 * the low byte of the address in video memory; 0 means he is not there. Only the tile numbers are
 * written, so the address goes up after each low byte.
 * WAITS: no; the caller sees to the vertical blank.
 * Entry: a, y and v are handed back where no hero is shown. Exit: a's high byte that of the last value
 * read, y the rest of it by ten, v bit 6 of the flag at $0008.
 */
struct r_a16_y16_v ScreenHealthWrite(u16 a, u16 y, bool v)
{
    struct r_a16_y16_v out = { a, y, v };
    if (rd8(event_flags) == 0) {
        return out;
    }
    wr8(VMAIN, 0);
    u8 place = rd8(status_line_place);
    if (place != 0) {
        out = ScreenHealthWriteHero(place, HERO_1);
    }
    place = rd8(recharge_tiles + 21);
    if (place != 0) {
        out = ScreenHealthWriteHero(place, HERO_2);
    }
    place = rd8(recharge_tiles + 37);
    if (place != 0) {
        out = ScreenHealthWriteHero(place, HERO_3);
    }
    return out;
}

/*
 * @routine C1:E369 ScreenHealthWriteHero
 * WHAT IT DOES: Writes one hero's hit points, a stroke and his most hit points.
 * HOW: $0008 is 0 for the first number, whose blanks stand in front, and $FF for the second, whose
 * blanks are counted in $0009 and put behind it.
 * WAITS: no.
 * Entry: a the place in the status line, x the hero's record. Exit: a's high byte that of the most hit
 * points, y that number by ten, v set.
 */
struct r_a16_y16_v ScreenHealthWriteHero(u8 a, u16 x)
{
    wr16(scratch_i, 0);
    wr16(VMADDL, (u16)((LINE_VRAM | a) - ROW_CELLS));
    (void)ScreenHealthNumber(rd16(object_hit_points + x));
    wr8(VMDATAL, TILE_SLASH);
    dec8(scratch_i);
    wr8(scratch_i + 1, 0);
    u16 most = rd16(object_hit_points_most + x);
    struct r_y16_v end = ScreenHealthNumber(most);
    return (struct r_a16_y16_v){ most, end.y, end.v };
}

/* A leading zero: a blank now, or one more to put behind the number. */
static void skip_digit(void)
{
    if (rd8(scratch_i) & 0x80) {
        inc8(scratch_i + 1);
    } else {
        wr8(VMDATAL, TILE_BLANK);
    }
}

/* A digit that shows, and the note that zeros from now on do too. */
static void show_digit(u8 digit)
{
    wr8(VMDATAL, (u8)(digit + TILE_DIGIT_0));
    dec8(scratch_a);
}

/*
 * @routine C1:E390 ScreenHealthNumber
 * WHAT IT DOES: Writes a number of up to three digits into the status line.
 * HOW: Divides by ten twice. Zeros in front are blanks, put in front of a first number ($0008 = 0) or
 * behind a second one ($0008 = $FF), so that both stand close to the stroke. $0000 is not 0 once a
 * digit was shown.
 * WAITS: no.
 * Entry: a the number. Exit: y the number by ten, v bit 6 of $0008.
 */
struct r_y16_v ScreenHealthNumber(u16 a)
{
    u8 units = ScreenDivideByTen(a);
    wr8(scratch_b, units);
    wr8(scratch_a, 0);
    u16 by_ten = rd16(RDDIVL);
    u8 tens = ScreenDivideByTen(by_ten);
    wr8(scratch_c, tens);

    u8 hundreds = rd8(RDDIVL);
    if (hundreds != 0) {
        show_digit(hundreds);
    } else {
        skip_digit();
    }
    tens = rd8(scratch_c);
    if (tens != 0 || (rd8(scratch_a) & 0x80)) {
        show_digit(tens);
    } else {
        skip_digit();
    }
    wr8(VMDATAL, (u8)(rd8(scratch_b) + TILE_DIGIT_0));

    u8 second = rd8(scratch_i);
    if (second & 0x80) {
        for (int blanks = 0; blanks < 2 && !(dec8(scratch_i + 1) & 0x80); blanks++) {
            wr8(VMDATAL, TILE_BLANK);
        }
    }
    return (struct r_y16_v){ by_ten, (second & 0x40) != 0 };
}

/*
 * @routine C1:E3FA ScreenDivideByTen
 * WHAT IT DOES: Divides a number by ten.
 * HOW: The hardware divider, with eight idle steps for it to finish.
 * WAITS: no.
 * Entry: y the number. Exit: a the rest; the quotient stays in the divider's register.
 */
u8 ScreenDivideByTen(u16 y)
{
    wr16(WRDIVL, y);
    wr8(WRDIVB, 10);
    return rd8(RDMPYL);
}
