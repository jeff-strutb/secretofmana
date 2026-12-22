/* What the buttons do on the screen where the buttons are assigned. */
#include "som.h"

enum {
    LEAVE_SCREEN = 0x01,        /* menu flags, $A20A */
    SEND_MAP = 0x02,
    CHARGE_CHOICE = 0x20,       /* menu state, $A212 */
    BUTTON_LIT = 0x40,
    SHOULDERS_TURNED = 0x80,
    TOP_TWO = 0xC0,             /* A and X in a pad's first byte, B and Y in the second */
    TO_RIGHT = 0x01,
    TO_LEFT = 0x02,
    NO_BUTTON = 4               /* the four round buttons are 0 to 3 */
};

/*
 * @routine C0:300C MenuControllerCancel
 * WHAT IT DOES: Select on the controller screen: undoes a change of the shoulder buttons, or leaves.
 * HOW: If the mark for a change is set it is taken away, the cancel sound plays, the three setups are
 * put back from the copy made when the screen opened, and the picture is drawn anew. Without the mark
 * it is the plain way out.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y as the last routine leaves it.
 */
u16 MenuControllerCancel(u16 y)
{
    if (!(rd8(menu_state) & SHOULDERS_TURNED)) {
        MenuPlainLeave();
        return y;
    }
    clear8(menu_state, SHOULDERS_TURNED);
    (void)MenuSoundCancel();
    MenuRestoreSetups();
    (void)MenuShowButtonOrders();
    y = MenuDrawShoulders();
    MenuKeepOrders();
    set8(menu_flags, SEND_MAP);
    return y;
}

/*
 * @routine C0:302F MenuControllerSet
 * WHAT IT DOES: Start on the controller screen: keeps the setups and leaves.
 * HOW: The setups go to where the pads are read and to the party's data each time; only a fresh press
 * leaves the screen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuControllerSet(void)
{
    MenuKeepSetups();
    if (!MenuPadSameAsBefore()) {
        set8(menu_flags, LEAVE_SCREEN);
        clear8(menu_state, CHARGE_CHOICE);
    }
}

/* Whether of the four round buttons only the asked one is held. */
static bool held_alone(u8 a_and_x, u8 b_and_y)
{
    u16 pad = MenuPadOffset();

    if ((rd8(DP(pads_held, pad)) & TOP_TWO) != a_and_x) {
        return false;
    }
    return (rd8(DP(pads_held + 1, pad)) & TOP_TWO) == b_and_y;
}

/*
 * @routine C0:3078 MenuControllerHoldA
 * WHAT IT DOES: A on the controller screen: picks the A button, number 3.
 * HOW: Only while X, B and Y are not held.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y.
 */
u16 MenuControllerHoldA(u16 y)
{
    if (held_alone(0x80, 0)) {
        return MenuControllerHoldButton(3, y);
    }
    MenuControllerNothing();
    return y;
}

/*
 * @routine C0:308D MenuControllerHoldB
 * WHAT IT DOES: B on the controller screen: picks the B button, number 2.
 * HOW: Only while A, X and Y are not held.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y.
 */
u16 MenuControllerHoldB(u16 y)
{
    if (held_alone(0, 0x80)) {
        return MenuControllerHoldButton(2, y);
    }
    MenuControllerNothing();
    return y;
}

/*
 * @routine C0:30A2 MenuControllerHoldX
 * WHAT IT DOES: X on the controller screen: picks the X button, number 1.
 * HOW: Only while A, B and Y are not held.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y.
 */
u16 MenuControllerHoldX(u16 y)
{
    if (held_alone(0x40, 0)) {
        return MenuControllerHoldButton(1, y);
    }
    MenuControllerNothing();
    return y;
}

/*
 * @routine C0:30B7 MenuControllerHoldY
 * WHAT IT DOES: Y on the controller screen: picks the Y button, number 0.
 * HOW: Only while A, X and B are not held.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y.
 */
u16 MenuControllerHoldY(u16 y)
{
    if (held_alone(0, 0x40)) {
        return MenuControllerHoldButton(0, y);
    }
    MenuControllerNothing();
    return y;
}

/*
 * @routine C0:30CA MenuControllerHoldButton
 * WHAT IT DOES: Lights the window of a held button and lets left and right turn the setup.
 * HOW: The first button held is remembered, and until all are let go no other one counts. The first
 * time round the cursor goes to it with a sound. Then the window is lit and the directions are looked at.
 * WAITS: no.
 * Entry: the button, 0 Y, 1 X, 2 B, 3 A, and Y, handed through. Exit: Y.
 */
u16 MenuControllerHoldButton(u8 button, u16 y)
{
    struct r_y16_drop turned;

    if (rd8(choice_columns + 1) == NO_BUTTON) {
        wr8(choice_columns + 1, button);
    }
    wr8(choice_columns, button);
    if (button != rd8(choice_columns + 1)) {
        MenuControllerNothing();
        return y;
    }
    wr8(choice_columns + 1, button);
    if (!(rd8(menu_state) & BUTTON_LIT)) {
        set8(menu_state, BUTTON_LIT);
        y = MenuSoundCursor();
        wr8(menu_choice, button);
    }
    y = MenuMarkChoice(y);
    turned = MenuControllerTurn(y);
    if (turned.drop) {
        return turned.y;
    }
    MenuControllerNothing();
    return turned.y;
}

/*
 * @routine C0:30FE MenuControllerNothing
 * WHAT IT DOES: The common return of the button routines.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuControllerNothing(void)
{
}

/*
 * @routine C0:30FF MenuControllerRelease
 * WHAT IT DOES: On the controller screen with no button held: ends the choice of a button.
 * HOW: Only at the first look after A, X, B or Y was let go: plays the taking sound, darkens the window,
 * lets the picture of the buttons turn to its new place and draws it, and forgets the button.
 * WAITS: as the turning picture does.
 * Entry: Y, handed through. Exit: Y as the last routine leaves it.
 */
u16 MenuControllerRelease(u16 y)
{
    u16 pad = MenuPadOffset();
    u8 held = rd8(DP(pads_held, pad));
    u8 before;

    held |= rd8(DP(pads_held + 1, pad));
    if (held != 0) {
        return y;
    }
    before = rd8(menu_pads_held_before + pad);
    before |= rd8(menu_pads_held_before + 1 + pad);
    if (!(before & TOP_TWO)) {
        return y;
    }
    y = MenuSoundConfirm().y;
    (void)MenuUnmarkChoice(y);
    MenuFindSetup();
    y = MenuShowButtonOrders();
    wr8(text_line, 0);
    wr8(choice_columns + 1, NO_BUTTON);
    set8(menu_flags, SEND_MAP);
    clear8(menu_state, BUTTON_LIT);
    return y;
}

/*
 * @routine C0:3134 MenuControllerShoulder
 * WHAT IT DOES: L or R on the controller screen: exchanges what the shoulder buttons do.
 * HOW: On a fresh press plays the taking sound, turns the two low bits of the member's setup over, draws
 * them, and marks that Select has something to undo.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y as the last routine leaves it.
 */
u16 MenuControllerShoulder(u16 y)
{
    u16 pad = MenuPadOffset();
    u8 now = rd8(DP(pads_held, pad));

    if (now != rd8(menu_pads_held_before + pad)) {
        (void)MenuSoundConfirm();
        y = MenuExchangeShoulders();
        set8(menu_state, SHOULDERS_TURNED);
    }
    return y;
}

/*
 * @routine C0:314B MenuControllerTurn
 * WHAT IT DOES: Left or right while a round button is held: turns what the four buttons do by one place.
 * HOW: Needs a change on the pad since the last look and nothing counts without one of the four buttons.
 * Bit 0 turns one way and bit 1 the other, each with the cursor's sound. Once past these tests the
 * original pulls a word too many from the stack and so returns past its caller; the caller had
 * nothing left to do.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y; drop is true when the caller's return was pulled.
 */
struct r_y16_drop MenuControllerTurn(u16 y)
{
    u16 pad = MenuPadOffset();
    u8 held = rd8(DP(pads_held + 1, pad));

    if (held == rd8(menu_pads_held_before + 1 + pad)) {
        return (struct r_y16_drop){ y, false };
    }
    held |= rd8(DP(pads_held, pad));
    if (!(held & TOP_TWO)) {
        return (struct r_y16_drop){ y, false };
    }
    if (rd8(DP(pads_held + 1, pad)) & TO_RIGHT) {
        MenuTurnOrderOn();
        y = MenuSoundCursor();
    }
    held = rd8(DP(pads_held + 1, pad));
    if (held != rd8(menu_pads_held_before + 1 + pad) && (held & TO_LEFT)) {
        MenuTurnOrderBack();
        y = MenuSoundCursor();
    }
    return (struct r_y16_drop){ y, true };
}
