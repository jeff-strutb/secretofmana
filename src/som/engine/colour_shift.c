/* All colours of the screen moved together towards lighter, darker or tinted. */
#include "som.h"

/* $002A: how the colours move, 0 when they do not. */
enum { SPRITES_TOO = 0x40, GOES_BACK = 0x80 };
enum { RED = 0x001F, GREEN = 0x03E0, BLUE_HIGH = 0x7C, TAKES_AWAY = 0x8000 };
enum { ALL_COLOURS = 0x200, SCREEN_COLOURS = 0x100, FIRST_MOVED = 0x20 };

/*
 * @routine C2:C7DD ScreenColoursExchange
 * WHAT IT DOES: Exchanges the palettes on the screen with the unmoved ones kept beside them.
 * HOW: Only while a movement of colours is on ($2A). 256 colours, the last first; called a second time it
 * puts everything back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenColoursExchange(void)
{
    if (rd8(colour_shift_mode) == 0) {
        return;
    }
    for (int i = ALL_COLOURS - 2; i >= 0; i -= 2) {
        u16 shown = rd16(moved_palettes + (u32)i);
        wr16(moved_palettes + (u32)i, rd16(screen_palettes + (u32)i));
        wr16(screen_palettes + (u32)i, shown);
    }
}

/*
 * @routine C2:C806 ScreenColoursKeep
 * WHAT IT DOES: Gets the palettes ready for a movement of all colours.
 * HOW: Copies the 256 colours to $BE00, the last first. Then the colour behind everything is copied to the
 * first place of the second row, so that it can be moved with the others.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenColoursKeep(void)
{
    for (int i = ALL_COLOURS - 2; i >= 0; i -= 2) {
        wr16(moved_palettes + (u32)i, rd16(screen_palettes + (u32)i));
    }
    wr16(screen_palettes + 32, rd16(screen_palettes));
}

/* The colour with the shift added, each part held at its highest. */
static u16 added(u16 colour)
{
    u8 red = (u8)((colour & RED) + rd8(scratch_a));
    if (red > RED) {
        red = RED;
    }
    u8 blue = (u8)((HI(colour) & BLUE_HIGH) + rd8(scratch_f));
    if (blue & 0x80) {
        blue = BLUE_HIGH;
    }
    wr16(scratch_g, W(blue, red));
    u16 green = (u16)((colour & GREEN) + rd16(scratch_c));
    if (green >= GREEN + 0x20) {
        green = GREEN;
    }
    return green | rd16(scratch_g);
}

/* The colour with the shift taken away, each part held at 0. */
static u16 taken_away(u16 colour)
{
    u8 red = (u8)((colour & RED) - rd8(scratch_a));
    if (red & 0x80) {
        red = 0;
    }
    u8 blue = (u8)((HI(colour) & BLUE_HIGH) - rd8(scratch_f));
    if (blue & 0x80) {
        blue = 0;
    }
    wr16(scratch_g, W(blue, red));
    u16 green = (u16)((colour & GREEN) - rd16(scratch_c));
    if (green & 0x8000) {
        green = 0;
    }
    return green | rd16(scratch_g);
}

/* Red or blue of the shift one step nearer to its end; an end of 0 leaves it where it is. */
static void step_part(u32 now, u32 end, u8 part, u8 one)
{
    u8 wanted = rd8(end) & part;
    if (wanted == 0) {
        return;
    }
    wr8(scratch_a, wanted);
    u8 value = rd8(now);
    if ((value & part) != wanted) {
        wr8(now, (u8)(value + one));
    }
}

/*
 * @routine C2:C820 ScreenColoursStep
 * WHAT IT DOES: One frame of a movement of all colours: works out the palettes and moves the shift one
 * step.
 * HOW: The shift at $010A is a colour whose three parts are added to those of each colour, or taken away
 * when bit 15 of $010C is set. 128 colours are moved, or all 256 with bit 6 of $2A; the first row, the
 * text's, is only copied, and the colour behind everything comes from the second row's first place. Then
 * each part of the shift goes up by one until it is that of $010C, or with bit 7 of $2A down to 0; one
 * frame after all are at 0 the movement is over and $2A is cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenColoursStep(void)
{
    enum { ONE_RED = 1, ONE_GREEN = 0x20, ONE_BLUE = 4 };

    u32 at = (rd8(colour_shift_mode) & SPRITES_TOO ? ALL_COLOURS : SCREEN_COLOURS) - 2;
    wr16(scratch_a, rd16(colour_shift_now) & RED);
    wr16(scratch_c, rd16(colour_shift_now) & GREEN);
    wr16(scratch_e, rd16(colour_shift_now) & 0x7C00);

    bool takes_away = (rd16(colour_shift_end) & TAKES_AWAY) != 0;
    for (; at >= FIRST_MOVED; at -= 2) {
        u16 colour = rd16(screen_palettes + at);
        wr16(moved_palettes + at, takes_away ? taken_away(colour) : added(colour));
    }
    for (; at != 0; at -= 2) {
        wr16(moved_palettes + at, rd16(screen_palettes + at));
    }
    wr16(moved_palettes, rd16(moved_palettes + 32));

    if (!(rd8(colour_shift_mode) & GOES_BACK)) {
        u16 green = rd16(colour_shift_end) & GREEN;
        if (green != 0) {
            wr16(scratch_a, green);
            u16 now = rd16(colour_shift_now);
            if ((now & GREEN) != green) {
                wr16(colour_shift_now, (u16)(now + ONE_GREEN));
            }
        }
        step_part(colour_shift_now, colour_shift_end, RED, ONE_RED);
        step_part(colour_shift_now + 1, colour_shift_end + 1, BLUE_HIGH, ONE_BLUE);
        return;
    }

    u8 left = rd8(colour_shift_now);
    left |= rd8(colour_shift_now + 1);
    if (left == 0) {
        wr8(colour_shift_mode, 0);
    }
    u8 low = rd8(colour_shift_now);
    if (low & RED) {
        wr8(colour_shift_now, (u8)(low - ONE_RED));
    }
    u8 high = rd8(colour_shift_now + 1);
    if (high & BLUE_HIGH) {
        wr8(colour_shift_now + 1, (u8)(high - ONE_BLUE));
    }
    u16 now = rd16(colour_shift_now);
    if (now & GREEN) {
        wr16(colour_shift_now, (u16)(now - ONE_GREEN));
    }
}
