/* Frames of a ring menu: waiting for the vertical blank, reading the pad, and
   letting a movement of the ring run to its end. */
#include "som.h"

/*
 * @routine C0:68EA RingMakeAndSettle
 * WHAT IT DOES: Makes the ring now chosen and lets it fly in to the end.
 * HOW: Two calls, for the code of bank D0.
 * WAITS: for the vertical blank, until the ring stands still.
 * Entry: nothing. Exit: 0, and two registers the last frame left.
 */
struct r_a16_x8_y16 RingMakeAndSettle(void)
{
    struct r_a16_y16 made = RingMake();
    return RingRunToRest(made.a, made.y);
}

/*
 * @routine C0:68F1 RingRunToRest
 * WHAT IT DOES: Lets the ring's movement run to its end.
 * HOW: One step a frame until $1812 is 0. The pad is not read.
 * WAITS: for the vertical blank, until the ring stands still.
 * Entry: only the high byte of the word means anything; a register handed on.
 * Exit: 0, and two registers the last frame left.
 */
struct r_a16_x8_y16 RingRunToRest(u16 a, u16 y)
{
    struct r_a16_x8_y16 frame = { a, 0, y };
    do {
        (void)RingWaitFrame_a16x16(frame.a);
        frame = RingMove((u8)frame.y);
        frame.a = rd16(ring_motion);
    } while (frame.a != 0);
    return frame;
}

/*
 * @routine C0:68FF RingMakePlain
 * WHAT IT DOES: Makes the ring now chosen, no longer as one opened by a choice.
 * HOW: Clears the top bit of $1803 first.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: only the high byte of the word means anything; a
 * register the ring's making left.
 */
struct r_a16_y16 RingMakePlain(void)
{
    clear8(ring_pick_flags, 0x80);
    return RingMake();
}

/*
 * @routine C0:6906 RingMake
 * WHAT IT DOES: Makes the ring now chosen and sets it flying in.
 * HOW: Movement 1 with step 1. Entered with 8-bit index registers it goes on
 * through the entry for those.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: only the high byte of the word means anything; a
 * register the ring's making left.
 */
struct r_a16_y16 RingMake(void)
{
    wr16(ring_motion, 1);
    wr16(ring_step, 1);
    return RingOpenSame();
}

struct r_a16_y8 fn_C06906_x8(void)
{
    wr16(ring_motion, 1);
    wr16(ring_step, 1);
    return fn_C06F72_x8();
}

/*
 * @routine C0:6914 RingRecallRing
 * WHAT IT DOES: Takes up the ring the character now shown had open last.
 * HOW: A byte for each character from $1870 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingRecallRing(void)
{
    u8 member = rd8(ring_character);
    wr8(ring_kind, rd8(ring_remembered + member));
}

/*
 * @routine C0:6922 RingWaitBackUp
 * WHAT IT DOES: Waits until the button that goes back is let go.
 * HOW: Reads the pad once a frame. Nothing found calls it.
 * WAITS: for the vertical blank, until the button is let go.
 * Entry: only the high byte of the word means anything; a register handed on.
 * Exit: nothing.
 */
void RingWaitBackUp(u16 a, u8 y)
{
    enum { PAD_BACK = 0x4000 };

    do {
        struct r_a16_y8 frame = RingFrame_a16x16(a, y);
        a = frame.a & PAD_BACK;
        y = frame.y;
    } while (a != 0);
}

/*
 * @routine C0:692D RingClearResult
 * WHAT IT DOES: Says that the menu goes on and that nothing is chosen yet.
 * HOW: 1 at $1826 and $80 in each of the four bytes of the result.
 * WAITS: no.
 * Entry: nothing. Exit: $8080.
 */
u16 RingClearResult(void)
{
    enum { NOTHING_CHOSEN = 0x8080 };

    wr16(ring_stays_open, 1);
    wr16(menu_action, NOTHING_CHOSEN);
    wr16(menu_action_who, NOTHING_CHOSEN);
    return NOTHING_CHOSEN;
}

/*
 * @routine C0:693F RingWaitFrameFar
 * WHAT IT DOES: Waits for the next frame, for the code of bank D0.
 * HOW: A call. The entries at other widths call the wait's entry of their width.
 * WAITS: for the vertical blank.
 * Entry: only the high byte means anything. Exit: the same.
 */
u16 RingWaitFrameFar(u16 a)
{
    return RingWaitFrame(a).a;
}

u16 RingWaitFrameFar_x16(u16 a)
{
    return RingWaitFrame_x16(a);
}

u16 RingWaitFrameFar_a16x16(u16 a)
{
    return RingWaitFrame_a16x16(a);
}

/* On to the start of the next vertical blank; bit 3 of $EC is work for the interrupt. */
static void wait_blank(void)
{
    enum { IN_BLANK = 0x80, FOR_INTERRUPT = 0x08 };

    while (rd8(HVBJOY) & IN_BLANK) {
    }
    while (!(rd8(HVBJOY) & IN_BLANK)) {
    }
    set8(blank_wanted, FOR_INTERRUPT);
}

/*
 * @routine C0:6943 RingWaitFrame
 * WHAT IT DOES: Waits for the next frame and shows the icon's name if asked to.
 * HOW: Lets a blank already begun pass, so that each call is a frame of its
 * own. Bit 3 of $EC is set for the interrupt. The call into bank D0
 * writes the name window. At other widths it does the same, through the entry
 * for 16-bit index registers.
 * WAITS: for the start of the vertical blank.
 * Entry: only the high byte means anything. Exit: only the high bytes mean
 * anything; that of the second is 0.
 */
struct r_a16_y16 RingWaitFrame(u16 a)
{
    wait_blank();
    a = RingCaptionFrame(a);
    return (struct r_a16_y16){ a, 0 };
}

u16 RingWaitFrame_x16(u16 a)
{
    wait_blank();
    return RingCaptionFrame_x16(a);
}

u16 RingWaitFrame_a16x16(u16 a)
{
    wait_blank();
    return RingCaptionFrame_x16(a);
}

/*
 * @routine C0:695A RingFrameFar
 * WHAT IT DOES: Waits for the next frame and reads the pad, for the code of
 * bank D0.
 * HOW: A call, at either width.
 * WAITS: for the vertical blank.
 * Entry: a register that is handed on. Exit: that register.
 */
u16 RingFrameFar(u8 y)
{
    return RingFrame(y).y;
}

u16 RingFrameFar_x16(u16 a, u8 y)
{
    return RingFrame_x16(a, y).y;
}

/*
 * @routine C0:695E RingFrame
 * WHAT IT DOES: Waits for the next frame and reads the pad.
 * HOW: The wait, then on into the next routine. At other widths the wait's entry
 * of that width.
 * WAITS: for the vertical blank.
 * Entry: a register that is handed on. Exit: the pad's word, twice the pad's
 * number, and that register.
 */
struct r_a16_x8_y16 RingFrame(u8 y)
{
    (void)RingWaitFrame(0); /* the word handed through the wait is not used after it */
    return RingReadPad(y);
}

struct r_a16_x8_y16 RingFrame_x16(u16 a, u8 y)
{
    (void)RingWaitFrame_x16(a);
    return RingReadPad(y);
}

struct r_a16_y8 RingFrame_a16x16(u16 a, u8 y)
{
    (void)RingWaitFrame_a16x16(a);
    struct r_a16_x8_y16 pad = RingReadPad(y);
    return (struct r_a16_y8){ pad.a, (u8)pad.y };
}

/*
 * @routine C0:6961 RingReadPad
 * WHAT IT DOES: Reads the pads and keeps the one that guides the menu.
 * HOW: A call reads them all; $1836 is the number of the menu's pad, and the
 * words of the pads lie from $42 on.
 * WAITS: no.
 * Entry: a register that is handed on. Exit: the pad's word, twice the pad's
 * number, and that register.
 */
struct r_a16_x8_y16 RingReadPad(u8 y)
{
    u16 left = MenuReadPadsDoor(y).y;
    u16 twice = (u16)((rd16(ring_pad_number) & 0xFF) << 1);
    u16 pad = rd16(pads_held + twice);
    wr16(ring_pad, pad);
    return (struct r_a16_x8_y16){ pad, (u8)twice, left };
}

/*
 * @routine C0:6977 RingLoadNewIcons
 * WHAT IT DOES: Loads the icons of a new ring, spread over two frames.
 * HOW: Wait, draw the icons, wait, send their colors. Entered with 8-bit index
 * registers it waits through the other entry.
 * WAITS: for the vertical blank, twice.
 * Entry: only the high byte means anything. Exit: nothing.
 */
void RingLoadNewIcons(u16 a)
{
    (void)RingWaitFrame_a16x16(a);
    a = RingSendIcons();
    (void)RingWaitFrame_a16x16(a);
    RingColors();
}

void fn_C06977_x8(u16 a)
{
    (void)RingWaitFrame_x16(a);
    a = RingSendIcons();
    (void)RingWaitFrame_x16(a);
    RingColors();
}
