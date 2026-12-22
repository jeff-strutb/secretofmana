/* The ring menus from opening to closing: a character's own, a shop's and the smith's.
   $1847 says which: 0 a character's, 1 buying, 2 selling, 3 the smith's. */
#include "som.h"

enum { KIND_BUY = 1, KIND_SELL = 2, KIND_FORGE = 3, WINDOW_MENU = 0xC0 };

/*
 * @routine C0:6594 RingOpenMember
 * WHAT IT DOES: Opens a character's ring menu and stays in it until it closes.
 * HOW: Keeps the stack pointer at $19CE, from where a choice deep in the menu
 * can leave all at once. A dead character has no menu. Else the menu is put
 * together, run frame by frame, and what was chosen is carried out.
 * WAITS: for the vertical blank, over and over, until the menu closes.
 * Entry: a number noted at $1820, and the records of the character and of the
 * one whose pad opens the menu. Exit: nothing.
 */
void RingOpenMember(u16 number, u16 owner, u16 opener)
{
    wr16(ring_scratch_word, number);
    wr16(ring_stack, stack_now());
    number = rd16(ring_scratch_word);
    wr8(ring_menu_kind, 0);
    RingStart(number, owner, opener);
    struct r_a16_y8_z member = RingFindMember();
    if (!member.z) {
        RingCloseReturn();
        return;
    }
    MenuShowPlace();
    struct r_a16_y16 opened = RingOpen();
    struct r_a16_y8 left = RingRunMember_a16x16(opened.a, (u8)opened.y);
    (void)RingSwapFly(left.a, left.y);
    RingClose();
}

/*
 * @routine C0:65BE RingClose
 * WHAT IT DOES: What follows every ring menu once it has closed.
 * HOW: After a character's own menu the characters' poses are looked over.
 * Unless the menu went over into a window, the text program is reset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingClose(void)
{
    if (rd8(ring_menu_kind) == 0) {
        (void)ActorDoorMarkGone();
    }
    if (rd8(menu_action) != WINDOW_MENU) {
        (void)TextDoorReset();
    }
    RingCloseReturn();
}

/*
 * @routine C0:65D4 RingCloseReturn
 * WHAT IT DOES: A step to the common way out, within a branch's reach.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingCloseReturn(void)
{
    RingFarReturn();
}

/* The menu's frames, from the point where the first one has been waited for. */
static struct r_a16_y8 run_member_menu(u8 y)
{
    for (;;) {
        struct r_a16_x8_y16 moved = RingMove(y);
        u16 a = moved.a;
        y = (u8)moved.y;
        if (rd8(ring_motion) == 0) {
            y = RingUpDown(y);
            a = RingTurn(a);
            struct r_a16_y8 pressed = RingButtonsMember(a, y);
            a = pressed.a;
            y = pressed.y;
        }
        if (rd8(menu_action) == WINDOW_MENU) {
            if (rd8(menu_action_what) & 0x80) {
                RingForgetPad();
                return (struct r_a16_y8){ a, y };
            }
            a = RingClearResult();
            wr16(ring_stays_open, 0);
            return RingRestoreScreen(a, y);
        }
        if (rd8(ring_stays_open) == 0) {
            return RingRestoreScreen(a, y);
        }
        y = (u8)RingFrame(y).y;
    }
}

/*
 * @routine C0:65D7 RingRunMember
 * WHAT IT DOES: Runs a character's ring menu until something is chosen or it
 * is closed.
 * HOW: Each frame: wait and read the pad, move the ring one step, and when it
 * stands still look at the pad: up and down for the ring, left and right for
 * the icon, then the buttons. Ends when $1826 is 0 or when the choice opens a
 * window menu; if that one has said it is done (top bit of $19F1), the colors
 * stay as they are. Entered with 16-bit registers for the first frame, it
 * does the same.
 * WAITS: for the vertical blank, once a frame.
 * Entry: a register that is handed on. Exit: only the high byte of the word
 * means anything; that register.
 */
struct r_a16_y8 RingRunMember(u8 y)
{
    return run_member_menu((u8)RingFrame(y).y);
}

struct r_a16_y8 RingRunMember_a16x16(u16 a, u8 y)
{
    return run_member_menu(RingFrame_a16x16(a, y).y);
}

/*
 * @routine C0:6608 RingRestoreScreen
 * WHAT IT DOES: Takes the menu off the screen.
 * HOW: Closes the name window and brings the saved colors back.
 * WAITS: for the vertical blank.
 * Entry: only the high byte of the word means anything; a register handed on.
 * Exit: the same two.
 */
struct r_a16_y8 RingRestoreScreen(u16 a, u8 y)
{
    y = RingCloseWindow(a, y);
    a = RingLightenScreen();
    RingForgetPad();
    return (struct r_a16_y8){ a, y };
}

/*
 * @routine C0:6610 RingForgetPad
 * WHAT IT DOES: Clears the three bytes at $CC, so that a button still down does
 * nothing in the field.
 * HOW: Two word writes, one byte apart.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingForgetPad(void)
{
    wr16(pads_pressed, 0);
    wr16(pads_pressed + 1, 0);
}

/*
 * @routine C0:6617 RingShopBuy
 * WHAT IT DOES: The ring menu of a shop where the party buys.
 * HOW: Sets the menu's kind to 1 and runs it as a shop's.
 * WAITS: for the vertical blank, over and over, until the menu closes.
 * Entry: a number noted at $1820, a word kept at $183E and the shop's number.
 * Exit: nothing.
 */
void RingShopBuy(u16 number, u16 word, u16 shop)
{
    RingStart(number, word, shop);
    wr8(ring_menu_kind, KIND_BUY);
    RingShopRun();
}

/*
 * @routine C0:6624 RingShopRun
 * WHAT IT DOES: Finds who guides the shop's menu and what is sold, and runs it.
 * HOW: One call and on into the next routine.
 * WAITS: for the vertical blank, over and over, until the menu closes.
 * Entry: nothing. Exit: nothing.
 */
void RingShopRun(void)
{
    ShopRingFindCustomer();
    RingShopOpenAndRun();
}

/*
 * @routine C0:6627 RingShopOpenAndRun
 * WHAT IT DOES: Opens a shop's menu and runs it until it closes.
 * HOW: The same opening as a character's menu, then the shop's own loop.
 * WAITS: for the vertical blank, over and over, until the menu closes.
 * Entry: nothing. Exit: nothing.
 */
void RingShopOpenAndRun(void)
{
    struct r_a16_y16 opened = RingOpen();
    (void)RingRunShop(opened.a, opened.y);
    RingShopClose();
}

/*
 * @routine C0:662D RingShopClose
 * WHAT IT DOES: Ends a shop's menu.
 * HOW: Puts back the four bytes that remember which ring each character had
 * open, which the shop's menu has used for itself.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingShopClose(void)
{
    wr16(ring_remembered, rd16(ring_remembered_kept));
    wr16(ring_remembered + 2, rd16(ring_remembered_kept + 2));
    RingClose();
}

/*
 * @routine C0:663E RingShopSell
 * WHAT IT DOES: The ring menu of a shop where the party sells.
 * HOW: Looks first whether the bags hold anything; if not, it only closes
 * again. The remembered rings are then put back from a copy not made this
 * time. Else the menu's kind is 2 and it runs as a shop's.
 * WAITS: for the vertical blank, over and over, until the menu closes.
 * Entry: a number noted at $1820, a word kept at $183E and the shop's number.
 * Exit: nothing.
 */
void RingShopSell(u16 number, u16 word, u16 shop)
{
    RingStart(number, word, shop);
    if (RingAreBagsEmpty((u8)word, (u8)shop).z) {
        RingShopClose();
        return;
    }
    wr8(ring_menu_kind, KIND_SELL);
    RingShopRun();
}

/*
 * @routine C0:6653 RingForge
 * WHAT IT DOES: The ring menu of the smith who tempers weapons.
 * HOW: The menu's kind is 3 and its ring the one of the weapons.
 * WAITS: for the vertical blank, over and over, until the menu closes.
 * Entry: a number noted at $1820, a word kept at $183E and the shop's number.
 * Exit: nothing.
 */
void RingForge(u16 number, u16 word, u16 shop)
{
    enum { RING_WEAPONS = 3 };

    RingStart(number, word, shop);
    wr8(ring_menu_kind, KIND_FORGE);
    wr8(ring_element, 0);
    ShopRingFindCustomer();
    wr8(ring_kind, RING_WEAPONS);
    RingShopOpenAndRun();
}

/*
 * @routine C0:666F RingRunShop
 * WHAT IT DOES: Runs a shop's or the smith's ring menu until it is closed.
 * HOW: Each frame: wait and read the pad, move the ring one step, and when it
 * stands still look at the pad. Only when selling is there more than one ring
 * to go up and down through. Ends when $1826 is 0.
 * WAITS: for the vertical blank, once a frame.
 * Entry: only the high byte of the word means anything; a register that is
 * handed on. Exit: that register.
 */
u8 RingRunShop(u16 a, u16 y)
{
    u8 kept = (u8)y;
    do {
        kept = RingFrame_a16x16(a, kept).y;
        struct r_a16_x8_y16 moved = RingMove(kept);
        a = moved.a;
        kept = (u8)moved.y;
        if (rd8(ring_motion) == 0) {
            if (rd8(ring_menu_kind) == KIND_SELL) {
                kept = RingUpDown(kept);
            }
            a = RingTurn(a);
            struct r_a16_y8 pressed = RingButtons(a, kept);
            kept = pressed.y;
        }
        a = rd16(ring_stays_open);
    } while (a != 0);
    return RingRestoreScreen(a, kept).y;
}

/*
 * @routine C0:6696 RingStart
 * WHAT IT DOES: What every ring menu begins with.
 * HOW: Notes the three values given and clears the three bytes of flags and the
 * word that says the menu goes on.
 * WAITS: no.
 * Entry: a number (its low byte is noted) and two words. Exit: nothing.
 */
void RingStart(u16 number, u16 owner, u16 opener)
{
    RingSetBanks();
    wr8(ring_scratch_word, (u8)number);
    wr8(ring_flags, 0);
    wr8(ring_pick_flags, 0);
    wr8(ring_end_flags, 0);
    (void)RingClearResult();
    wr16(ring_stays_open, 0);
    wr16(ring_owner_record, owner);
    wr16(ring_opener_record, opener);
}

/*
 * @routine C0:66B5 RingOpen
 * WHAT IT DOES: Puts a menu on the screen and sets the ring flying in.
 * HOW: Saves the colors, opens the name window, loads the small pictures, reads
 * the pad once, and starts movement 5 with step -1. If the button of bit 14 is
 * already down, bit 3 of $1804 has it left alone until it is let go. The
 * remembered rings are copied, for shops use them for themselves.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: only the high byte of the word means anything; a
 * register the ring's making left.
 */
struct r_a16_y16 RingOpen(void)
{
    enum { FLY_IN = 5, BACK_IS_DOWN = 0x08 };

    u16 a = RingShopkeeperAndDarken();
    RingOpenWindow(a);
    RingSendFrameTiles();
    (void)RingClearResult();
    u16 pad = RingReadPad(0).a; /* the register handed on is not used here */
    if (HI(pad) & 0x40) {
        set8(ring_end_flags, BACK_IS_DOWN);
    }
    wr16(ring_motion, FLY_IN);
    wr16(ring_step, 0xFFFF);
    wr16(ring_unread_word, 0);
    wr16(ring_remembered_kept, rd16(ring_remembered));
    wr16(ring_remembered_kept + 2, rd16(ring_remembered + 2));
    return RingOpenSame();
}
