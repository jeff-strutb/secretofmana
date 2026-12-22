/* The shopkeeper's texts and the answers to them. */
#include "som.h"

enum { YES = 0x80, NO = 0x40 };                 /* the two buttons in $1801 */
enum { ANY_BUTTON = 0xCFC0 };                   /* in $1800, all but select and start */
enum { TEXT_AGAIN = 0x04 };                     /* bit of $1802 */
enum { GEAR_CHANGED = 0x02, RING_MOVES = 0x40 };        /* bits of $1803 */
enum { TEXT_STAYS = 0x80 };                     /* bit of $1804 */
enum { TEXT_OPEN = 0x01 };                      /* bit of $1D04 */

/*
 * @routine C0:7E30 ShopAsk
 * WHAT IT DOES: Asks whether the chosen thing is really meant, and waits for yes or no.
 * HOW: The entry blinks while the question at D9:FEEC (Japan D9:FE9F) stands. Only one of the two buttons
 * alone counts. After a no the ring's text is written again.
 * WAITS: for the answer.
 * Entry: nothing. Exit: what the last frame leaves; `z` for yes.
 */
struct r_a16_y16_z ShopAsk(void)
{
    set8(ring_pick_flags, RING_MOVES);
    u8 owner = RingPickEntry().y;
    set8(ring_end_flags, TEXT_STAYS);
    struct r_a16_y16 last = ShopSay(VER(0xFEEC, 0xFE9F), owner);
    clear8(ring_end_flags, TEXT_STAYS);

    u8 pressed = rd8(ring_pad_high);
    while (pressed != YES && pressed != NO) {
        last = ShopFrame(W(HI(last.a), pressed), last.y);
        pressed = rd8(ring_pad_high);
    }
    if (pressed == NO) {
        set8(ring_pick_flags, GEAR_CHANGED);
        last.a = ShopRingText(W(HI(last.a), GEAR_CHANGED));
    }
    last = ShopFrame(RingStopBlinking(), last.y);
    clear8(ring_pick_flags, RING_MOVES);
    return (struct r_a16_y16_z){ W(HI(last.a), RING_MOVES), last.y, pressed == YES };
}

/*
 * @routine C0:7E80 ShopFrame
 * WHAT IT DOES: Lets a frame pass while a text or a question stands, and reads the buttons.
 * HOW: The ring is drawn on only while an entry of it blinks.
 * WAITS: for the vertical blank.
 * Entry: a value of which the high byte is handed on, a value for the drawing. Exit: the buttons; what the
 * drawing leaves.
 */
struct r_a16_y16 ShopFrame(u16 rest, u16 y)
{
    y = RingFrame_x16(rest, LO(y)).y;
    if (rd8(ring_pick_flags) & RING_MOVES) {
        y = RingMove(LO(y)).y;
    }
    return (struct r_a16_y16){ rd16(ring_pad), y };
}

/*
 * @routine C0:7E95 ShopShowText
 * WHAT IT DOES: Shows a text of the shopkeeper and waits until a button is pressed for it.
 * HOW: A text that still stands is closed first. The address goes to $1D01 and the bank, D9, to $1D03. The
 * buttons must all be up once before a press counts. Then the ring's own text comes back, unless the
 * shopkeeper's is to stay.
 * WAITS: while the text is written, and for a button.
 * Entry: the text's address in D9, a value for the text routines. Exit: A (its high byte) as the last
 * routine leaves it, and Y as the last frame left it.
 */
struct r_a16_y16 ShopShowText(u16 text, u16 y)
{
    if (rd8(text_status) & TEXT_OPEN) {
        (void)TextDoorReset();
    }
    wr8(text_bank, 0xD9);
    wr16(text_pointer, text);
    struct r_a16_y16 last = TextDoorMessageFrame(LO(y));
    last.a = RingWaitTextEnd(last.a);
    do {
        last.a = RingWaitTextEnd(last.a);
        last = ShopFrame(last.a, last.y);
    } while ((last.a & ANY_BUTTON) != 0);
    do {
        last = ShopFrame(last.a, last.y);
    } while ((last.a & ANY_BUTTON) == 0);

    if (rd8(ring_end_flags) & TEXT_STAYS) {
        ShopTalkReturn();
        return last;
    }
    last.a = ShopRingText(last.a);
    return last;
}

/*
 * @routine C0:7ED5 ShopRingText
 * WHAT IT DOES: Has the ring's own text written again, and waits until it is.
 * HOW: Bit 2 of $1802 asks for it.
 * WAITS: while the text is written.
 * Entry: a value of which the high byte is handed on. Exit: A (its high byte) as the waiting leaves it. Y is
 * left as it was.
 */
u16 ShopRingText(u16 rest)
{
    set8(ring_flags, TEXT_AGAIN);
    rest = RingWaitTextEnd(W(HI(rest), TEXT_AGAIN));
    ShopTalkReturn();
    return rest;
}

/*
 * @routine C0:7EDE ShopTalkReturn
 * WHAT IT DOES: Nothing.
 * HOW: The return that two routines share.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopTalkReturn(void)
{
}
