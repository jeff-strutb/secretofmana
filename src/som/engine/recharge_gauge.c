/* The number that shows how far a hero's strength has come back after a blow. */
#include "som.h"

enum { BLANK = 0x0B, FULL = 100 };

/*
 * @routine C0:EBB6 StatusRechargeStep
 * WHAT IT DOES: Shows how far a hero's weapon has recharged, from 0 to 100 with
 * its sign, and takes the number away a while after it is full.
 * HOW: The hero's row of seven bytes at $0A50 takes tile numbers. While the
 * counter runs, each hero's number is redrawn in one frame of four: the counter
 * times 100, divided by the time it started from, which is half of 100 less
 * the figure at $189, plus 50; the digits are what that leaves of 100. The two
 * colours of the number go to one of two palettes by bit 5 of $1D04. A hero the
 * player leads whose colours do not move yet gets them set moving. When the
 * counter is at 0 it is held there, one round after another, while the high
 * digit of $63 counts to 16; at 4 another routine is called, and at the end
 * the row is cleared.
 * WAITS: no.
 * Entry: a the counter, x the record's offset. Exit: y the place in the row
 * table, or half of it, or what the colour routine leaves.
 */
u16 StatusRechargeStep(u8 a, u16 x)
{
    u16 row = (u16)(W(LO(x), HI(x)) << 3);
    wr16(recharge_tiles + 6 + row, 0x2817);

    if (a == 0) {
        u8 held = (u8)(rd8(hero_run_and_figure + x) + 0x10);
        wr8(hero_run_and_figure + x, held);
        held &= 0xF0;
        if (held == 0) {
            wr8(recharge_tiles + row, 0);
            wr8(recharge_tiles + 1 + row, 0);
            wr8(recharge_tiles + 2 + row, 0);
            wr8(recharge_tiles + 3 + row, 0);
            wr8(recharge_tiles + 4 + row, 0);
            u16 left = ObjectColoursMarkHero(W(0x28, 0), x, row, true, false).y;
            if (rd8(object_player + x) != 0) {
                ObjectAskSoundAtPlace(0xA6, x);
            }
            return left;
        }
        inc8(object_recharge + x);
        if (held == 0x40) {
            ObjectColoursStopSpecial(x);
        }
    }

    wr8(WRMPYA, a);
    wr8(WRMPYB, FULL);
    wr8(scratch_a, HI(x) >> 1);
    u8 turn = rd8(frame_counter) & 3;
    if (turn != rd8(scratch_a)) {
        return row;
    }

    u8 whole = (u8)(FULL - rd8(actor_agility + x));
    wr8(scratch_a, (u8)((whole >> 1) + 50));
    wr16(WRDIVL, rd16(RDMPYL));
    wr8(WRDIVB, rd8(scratch_a));
    wr8(recharge_tiles + row, 0x14);
    wr8(recharge_tiles + 4 + row, 0x15);
    StatusRechargeDigits();
    wr8(recharge_tiles + 1 + row, (u8)(rd8(scratch_c) + 8));
    wr8(recharge_tiles + 2 + row, (u8)(rd8(scratch_b) + 8));
    wr8(recharge_tiles + 3 + row, (u8)(rd8(scratch_a) + 8));

    u16 colours = row >> 1;
    bool other_palette = (rd16(text_status) & 0x20) != 0;
    u16 second = rd16(recharge_colours + 2);
    wr16((other_palette ? (map_colours + 12) : (screen_palettes + 12)) + colours, rd16(recharge_colours));
    wr16((other_palette ? (map_colours + 14) : (screen_palettes + 14)) + colours, second);

    if (x >= 0x600 || rd8(object_player + x) == 0 || rd8(object_recharge + x) < 2) {
        return colours;
    }
    u8 cycle = rd8(palette_cycle_flags + x);
    if (cycle & 0x80) {
        return colours;
    }
    return ObjectColoursMarkHero(W(HI(second), cycle), x, colours, false, false).y;
}

/*
 * @routine C0:ECB1 StatusRechargeDigits
 * WHAT IT DOES: Makes the digits of 101 less the quotient of the last division,
 * at most 100.
 * HOW: Divides by ten in hardware twice. Digits that are not needed are 11, an
 * empty tile.
 * WAITS: no.
 * Entry: the hardware's quotient. Exit: the digits in $00 (ones), $01 and $02.
 */
void StatusRechargeDigits(void)
{
    wr8(scratch_a, BLANK);
    wr8(scratch_b, BLANK);
    wr8(scratch_c, BLANK);

    u8 number = (u8)(FULL + 1 - rd8(RDDIVL));
    if (number > FULL) {
        number = FULL;
    }
    if (number < 10) {
        wr8(scratch_a, number);
        return;
    }
    StatusDivideByTen(number);
    wr8(scratch_a, rd8(RDMPYL));
    number = rd8(RDDIVL);
    if (number < 10) {
        wr8(scratch_b, number);
        return;
    }
    StatusDivideByTen(number);
    wr8(scratch_b, rd8(RDMPYL));
    wr8(scratch_c, rd8(RDDIVL));
}

/*
 * @routine C0:ECF1 StatusDivideByTen
 * WHAT IT DOES: Divides a byte by ten in hardware.
 * HOW: Gives the divider its numbers and lets the time pass that it takes.
 * WAITS: only the few cycles of the division.
 * Entry: a the number. Exit: the quotient and the rest in the hardware.
 */
void StatusDivideByTen(u8 a)
{
    wr8(WRDIVL, a);
    wr8(WRDIVH, 0);
    wr8(WRDIVB, 10);
}
