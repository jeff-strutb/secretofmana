/* What the pad does while a ring menu stands still. */
#include "som.h"

enum {
    /* the high byte of the pad's word, at $1801 */
    PAD_RIGHT = 0x01,
    PAD_LEFT = 0x02,
    PAD_DOWN = 0x04,
    PAD_UP = 0x08,
    /* the pad's word at $1800 */
    PAD_NEXT_MEMBER = 0x0040,
    PAD_BACK = 0x4000,
    PAD_CHOOSE = 0x8000
};

/*
 * @routine C0:66F3 RingTurn
 * WHAT IT DOES: Left and right: sets the ring turning by one icon.
 * HOW: $1806 is the direction, -1 for right and 1 for left. A ring at rest
 * waits 30 frames before it goes on turning by itself; the other direction may
 * be taken up at once. When the pad is let go and the turn is done, the
 * direction is cleared, the place is remembered and bit 2 of $1802 asks for the
 * icon's name to be shown.
 * WAITS: no.
 * Entry: only the high byte of the word means anything. Exit: the same.
 */
u16 RingTurn(u16 a)
{
    enum { SHOW_NAME = 0x04, FIRST_DELAY = 30 };

    if (rd8(ring_step) != 0) {
        return a;
    }
    u8 pad = rd8(ring_pad_high);
    if (!(pad & (PAD_RIGHT | PAD_LEFT))) {
        if (rd8(ring_turning) != 0) {
            return a;
        }
        if (rd8(ring_turn) != 0) {
            set8(ring_flags, SHOW_NAME);
            wr8(ring_turn, 0);
            return RingRemember().a;
        }
        clear8(ring_flags, SHOW_NAME);
        return a;
    }

    u8 direction = (pad & PAD_RIGHT) ? 0xFF : 1;
    bool turn;
    if (rd8(ring_turn) == 0) {
        wr8(ring_turn_delay, FIRST_DELAY);
        turn = true;
    } else if (rd8(ring_turn) == direction) {
        turn = false;
    } else {
        turn = rd8(ring_turning) == 0;
    }
    if (turn) {
        wr8(ring_turn, direction);
    }
    clear8(ring_flags, SHOW_NAME);
    return a;
}

/*
 * @routine C0:6740 RingUpDown
 * WHAT IT DOES: Up and down: goes to the ring before or after.
 * HOW: Starts movement 2 with step 1 for up, 4 with step -1 for down. Not while
 * the ring turns nor while a chosen thing is shown (top bit of $1803).
 * WAITS: no.
 * Entry: a register that is handed on. Exit: the same, or 2 or 4 once the pad
 * was looked at.
 */
u8 RingUpDown(u8 y)
{
    enum { MOVE_UP = 2, MOVE_DOWN = 4 };

    if (rd8(ring_turn) != 0) {
        return y;
    }
    if (rd8(ring_pick_flags) & 0x80) {
        return y;
    }
    u8 pad = rd8(ring_pad_high);
    u8 movement = (pad & PAD_UP) ? MOVE_UP : MOVE_DOWN;
    if (pad & (PAD_UP | PAD_DOWN)) {
        wr8(ring_motion, movement);
        wr8(ring_step, movement == MOVE_UP ? 1 : 0xFF);
        clear8(ring_pick_flags, 0x40);
    }
    return movement;
}

/*
 * @routine C0:6775 RingButtonsMember
 * WHAT IT DOES: The buttons in a character's menu: one goes on to the next
 * character's menu, the others are as in every menu.
 * HOW: If there is another character to go to, his ring is made and flies in,
 * and the button must be let go before anything else counts.
 * WAITS: for the vertical blank, until the button is let go.
 * Entry: only the high byte of the word means anything; a register handed on.
 * Exit: the same two.
 */
struct r_a16_y8 RingButtonsMember(u16 a, u8 y)
{
    if (rd8(ring_motion) != 0) {
        return RingButtons(a, y);
    }
    if (!(rd8(ring_pad) & PAD_NEXT_MEMBER)) {
        return RingButtons(a, y);
    }
    (void)RingRemember();
    struct r_a16_y16_z next = RingNextMember();
    if (next.z) {
        return RingButtons_a16x16(next.a, next.y);
    }
    RingRecallRing();
    struct r_a16_y16 made = RingMakePlain();
    clear8(ring_pick_flags, 0x48);
    struct r_a16_x8_y16 frame = { made.a, 0, made.y };
    do {
        frame = RingFrame_x16(frame.a, (u8)frame.y);
        frame = RingMove((u8)frame.y);
    } while (rd8(ring_pad) & PAD_NEXT_MEMBER);
    return RingButtons_x16(frame.a, frame.y);
}

/* The button that chooses, once the one that goes back is dealt with. */
static struct r_a16_y8 choose(u16 a, u16 y, bool narrow)
{
    enum { TARGET_ASKED = 0x80 };

    if (rd8(ring_turn) != 0) {
        RingButtonsDoneNear();
        return (struct r_a16_y8){ a, (u8)y };
    }
    if (rd8(ring_motion) != 0) {
        RingButtonsDoneNear();
        return (struct r_a16_y8){ a, (u8)y };
    }
    a = rd16(ring_pad);
    if (!(a & PAD_CHOOSE)) {
        RingButtonsDoneNear();
        return (struct r_a16_y8){ a, (u8)y };
    }
    (void)RingRemember();
    if (rd8(ring_kind) != 1) {
        return RingChoose((u8)y);
    }
    if (rd8(ring_pick_flags) & TARGET_ASKED) {
        return RingChoose((u8)y);
    }
    set8(ring_pick_flags, TARGET_ASKED);
    return narrow ? fn_C06887_x8() : RingShowNew();
}

/* All of the buttons; `narrow` picks the width the spells' ring is made at. */
static struct r_a16_y8 look_at_buttons(u16 a, u16 y, bool narrow)
{
    enum { BACK_IS_DOWN = 0x08, CLOSE = 6, RING_GEAR = 2 };

    if (rd8(ring_end_flags) & BACK_IS_DOWN) {
        if (rd8(ring_pad_high) & HI(PAD_BACK)) {
            return choose(a, y, narrow);
        }
        clear8(ring_end_flags, BACK_IS_DOWN);
    }
    a = rd16(ring_pad);
    if (!(a & PAD_BACK)) {
        return choose(a, y, narrow);
    }

    (void)RingRemember();
    bool let_go = false;
    if (rd8(ring_pick_flags) & 0x40) {
        clear8(ring_pick_flags, 0x40);
        (void)RingStopBlinking();
        wr16(ring_pad, 0);
        struct r_a16_x8_y16 moved = RingMove((u8)y);
        a = moved.a;
        y = moved.y;
        let_go = true;
    } else if (rd8(ring_pick_flags) & 0x88) {
        (void)RingRemember();
        if (rd8(ring_pick_flags) & 0x08) {
            clear8(ring_pick_flags, 0xC8);
            wr8(ring_kind, RING_GEAR);
        }
        struct r_a16_y16 made = RingMakePlain();
        struct r_a16_x8_y16 shown = RingRunToRest(made.a, made.y);
        struct r_a16_y8 up = RingWaitButtonsUp_a16x16(shown.a, (u8)shown.y);
        a = up.a;
        y = up.y;
    } else {
        u8 opener = rd8(ring_opener);
        if (opener != rd8(ring_character)) {
            wr8(ring_character, opener);
            RingRecallRing();
            struct r_a16_y16 made = RingMake();
            struct r_a16_x8_y16 shown = RingRunToRest(made.a, made.y);
            a = shown.a;
            y = shown.y;
            let_go = true;
        } else {
            RingSoundOpen_a16();
            wr16(ring_motion, CLOSE);
            wr16(ring_step, 1);
            struct r_a16_x8_y16 shown = RingRunToRest(1, y);
            a = shown.a;
            y = shown.y;
            wr16(ring_stays_open, 0);
        }
    }

    if (let_go) {
        do {
            struct r_a16_y8 frame = RingFrame_a16x16(a, (u8)y);
            a = frame.a & PAD_BACK;
            y = frame.y;
        } while (a != 0);
    }
    return choose(a, y, narrow);
}

/*
 * @routine C0:67A8 RingButtons
 * WHAT IT DOES: The two buttons every ring menu has: one goes back a step, the
 * other chooses the icon at the top.
 * HOW: Going back undoes, in this order: a thing marked for a change (bit 6 of
 * $1803), a ring opened by a choice (bits 7 and 3), another character's menu;
 * with none of these the ring flies out and the menu ends. The button has to be
 * let go in between, and one held since the menu opened does not count. Choosing
 * works when the ring is at rest: in ring 1 the first press opens the chosen
 * icon's own ring, any other press carries the choice out. Entered with 16-bit
 * registers it does the same; only the ring made by a first press in ring 1 is
 * then made through the entries for 8-bit index registers.
 * WAITS: for the vertical blank, until rings have moved and buttons are let go.
 * Entry: only the high byte of the word means anything; a register handed on.
 * Exit: the same two.
 */
struct r_a16_y8 RingButtons(u16 a, u8 y)
{
    return look_at_buttons(a, y, false);
}

struct r_a16_y8 RingButtons_a16x16(u16 a, u16 y)
{
    return look_at_buttons(a, y, true);
}

struct r_a16_y8 RingButtons_x16(u16 a, u16 y)
{
    return look_at_buttons(a, y, true);
}

/*
 * @routine C0:6875 RingShowChosen
 * WHAT IT DOES: Shows the ring a choice has led to.
 * HOW: If the call finds the bags empty of armor, there may be no ring to show:
 * the menu goes to ring 2 and bits 1, 3, 6 and 7 of $1803 are cleared. Either
 * way the ring now chosen is made.
 * WAITS: for the vertical blank, until the buttons are let go.
 * Entry: nothing. Exit: only the high byte of the word means anything; a
 * register handed on.
 */
struct r_a16_y8 RingShowChosen(void)
{
    if (RingAreBagsEmpty(0, 0).z) {
        wr8(ring_kind, 2);
        clear8(ring_pick_flags, 0xCA);
    }
    return RingShowNew();
}

/* The end of both entries of the next routine. */
static struct r_a16_y8 show_new_ring(u16 a, u8 y)
{
    enum { SHOW_NAME = 0x04 };

    set8(ring_flags, SHOW_NAME);
    struct r_a16_y8 up = RingWaitButtonsUp_x16(a, y);
    RingButtonsDoneNear();
    return up;
}

/*
 * @routine C0:6887 RingShowNew
 * WHAT IT DOES: Makes the ring now chosen, sets it flying in and waits for the
 * buttons to be let go.
 * HOW: Bit 2 of $1802 asks for the icon's name to be shown. Entered with 8-bit
 * index registers it makes the ring through the entry for those.
 * WAITS: for the vertical blank, until the buttons are let go.
 * Entry: nothing. Exit: only the high byte of the word means anything; a
 * register handed on.
 */
struct r_a16_y8 RingShowNew(void)
{
    struct r_a16_y16 made = RingMake();
    return show_new_ring(made.a, (u8)made.y);
}

struct r_a16_y8 fn_C06887_x8(void)
{
    struct r_a16_y8 made = fn_C06906_x8();
    return show_new_ring(made.a, made.y);
}

/*
 * @routine C0:6894 RingButtonsDoneNear
 * WHAT IT DOES: A step to the end of the buttons, within a branch's reach.
 * HOW: A branch.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingButtonsDoneNear(void)
{
    RingButtonsDone();
}

/* Frames until neither of the two buttons is down. */
static struct r_a16_y8 wait_let_go(u16 a, u8 y)
{
    do {
        y = (u8)RingFrame_x16(a, y).y;
        y = (u8)RingMove(y).y;
        a = rd16(ring_pad) & (PAD_BACK | PAD_CHOOSE);
    } while (a != 0);
    return (struct r_a16_y8){ a, y };
}

/*
 * @routine C0:6896 RingWaitButtonsUp
 * WHAT IT DOES: Lets the menu go on moving until both buttons are let go.
 * HOW: Reads the pad and moves the ring once a frame. The entries at other
 * widths differ only in the entry of the wait they call.
 * WAITS: for the vertical blank, until the buttons are let go.
 * Entry: a register that is handed on. Exit: 0; that register.
 */
struct r_a16_y8 RingWaitButtonsUp(u8 y)
{
    y = (u8)RingFrame(y).y;
    y = (u8)RingMove(y).y;
    u16 a = rd16(ring_pad) & (PAD_BACK | PAD_CHOOSE);
    if (a != 0) {
        return RingWaitButtonsUp_a16x16(a, y);
    }
    return (struct r_a16_y8){ a, y };
}

struct r_a16_y8 RingWaitButtonsUp_x16(u16 a, u8 y)
{
    return wait_let_go(a, y);
}

struct r_a16_y8 RingWaitButtonsUp_a16x16(u16 a, u8 y)
{
    return wait_let_go(a, y);
}

/*
 * @routine C0:68A7 RingChoose
 * WHAT IT DOES: Carries out the choice of the icon at the top.
 * HOW: The call does what the icon stands for. If the menu is to end, the
 * small pictures are taken off the screen. Else bits left in $1804 and $1803 say
 * what is to be shown now: bit 6 of $1804 nothing new; bit 4 of it or bit 6 of
 * $1803 the same ring, once the buttons are up, unless a window menu follows;
 * bit 1 of $1803 the same; none of them a new ring. The call can also say that
 * all is done, and then this routine ends at once.
 * WAITS: for the vertical blank, until the buttons are let go.
 * Entry: a register that is handed on. Exit: only the high byte of the word
 * means anything; that register.
 */
struct r_a16_y8 RingChoose(u8 y)
{
    enum { WINDOW_MENU = 0xC0 };

    struct r_a16_y8_drop done = RingPress(y);
    struct r_a16_y8 left = { done.a, done.y };
    if (done.drop) {
        return left;
    }
    if (rd8(ring_stays_open) == 0) {
        RingHideSprites();
        return left;
    }
    if (rd8(ring_end_flags) & 0x40) {
        RingButtonsDone();
        return left;
    }
    bool same_ring = (rd8(ring_end_flags) & 0x10) != 0;
    if (!same_ring) {
        u8 flags = rd8(ring_pick_flags);
        if (!(flags & 0x40)) {
            if (!(flags & 0x02)) {
                return RingShowChosen();
            }
            left = RingWaitButtonsUp(left.y);
            RingButtonsDone();
            return left;
        }
    }
    if (rd8(menu_action) != WINDOW_MENU) {
        left = RingWaitButtonsUp(left.y);
    }
    RingButtonsDone();
    return left;
}

/*
 * @routine C0:68E0 RingButtonsDone
 * WHAT IT DOES: The end of the buttons' work for this frame.
 * HOW: Clears bit 1 of $1803.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingButtonsDone(void)
{
    clear8(ring_pick_flags, 0x02);
}
