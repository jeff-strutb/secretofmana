/* ring_menu.c: the ring menus from opening to closing: a character's own, a shop's and the smith's. */
#include "menu/ring_menu.h"

#include "actor/actor.h"
#include "input/controls.h"
#include "menu/ring.h"
#include "menu/ring_buttons.h"
#include "menu/ring_exchange.h"
#include "menu/ring_list.h"
#include "menu/ring_open.h"
#include "menu/ring_wait.h"
#include "menu/text.h"

/* Where the characters' rings were left before the menu now open: a shop's menu uses these places for itself. */
static KEEP RingKind kinds_before[HEROES];
static KEEP int items_before;

/*
 * @routine C0:6696 RingStart
 * WHAT IT DOES: What every ring menu begins with: nothing of the last one goes on. Which menu that was is still known.
 */
static void RingStart(bool upper_palettes)
{
    ring.upper_palettes = upper_palettes;
    ring.caption_wanted = false;
    ring.window_was_open = false;
    ring.gear_changed = false;
    ring.armour_only = false;
    ring.picking_target = false;
    ring.first_picked = false;
    ring.spells_open = false;
    ring.back_held = false;
    ring.pad_before = 0xFFFF;           /* what is down already is no new press */
    ring.pressed_early = 0;
    ring.refused = false;
    ring.swaps = false;
    ring.trading = false;
    ring.text_stays = false;
    ring.talk = RING_TALK_NONE;
    ring.talk_waits = false;
    ring.lets_go = false;
    RingClearResult();
    ring.stays_open = false;
}

/*
 * @routine C0:6610 RingForgetPad
 * WHAT IT DOES: Forgets the buttons pressed, so that one still down does nothing on the map.
 */
static void RingForgetPad(void)
{
    for (int i = 0; i < COUNT(g.pads_pressed); i++)
        g.pads_pressed[i] = 0;
}

/*
 * @routine C0:66B5 RingOpen
 * WHAT IT DOES: Puts a menu on the screen and sets the ring flying in.
 * HOW: If the button that goes back is already down, it is left alone until it is let go.
 */
static Progress RingOpen(void)
{
    enum { DARKEN, FRAME, WINDOW };
    static KEEP Step step;

    switch (step_at(&step)) {
    case DARKEN:
        RingShopkeeperAndDarken();
        step_to(&step, FRAME);
        return RingWait();
    case FRAME:
        RingCaptionFrame();
        step_to(&step, WINDOW);
        break;
    }
    if (RingOpenWindow() == WAITING)
        return WAITING;

    RingSendFrameTiles();
    RingClearResult();
    RingReadPad();
    if (flow_leaving())
        return WAITING;
    ring.back_held = (ring.pad & BUTTON_Y) != 0;
    ring.motion = RING_OPENS;
    ring.step = -1;
    for (int i = 0; i < HEROES; i++)
        kinds_before[i] = ring.kind_left[i];
    items_before = ring.items_left_at;
    RingOpenSame();
    return step_end(&step);
}

/*
 * @routine C0:6608 RingRestoreScreen
 * WHAT IT DOES: Takes the menu off the screen: closes the name's window and brings the kept colours back.
 */
static Progress RingRestoreScreen(void)
{
    if (RingCloseWindow() == WAITING)
        return WAITING;
    RingLightenScreen();
    RingForgetPad();
    return DONE;
}

/*
 * @routine C0:65BE RingClose
 * WHAT IT DOES: What follows every ring menu once it has closed.
 */
static void RingClose(void)
{
    if (ring.menu == RING_MENU_CHARACTER)
        ActorMarkGone();
    if (g.menu_action != ACTION_SCREEN)
        TextResetSteps();
}

/*
 * @routine C0:65D7 RingRunMember
 * @routine C0:666F RingRunShop
 * WHAT IT DOES: Runs a ring menu until something is chosen or it is closed, and takes it off the screen.
 * HOW: Each frame the pad is read and the ring moves one step; when it stands still the buttons are looked at. A shop has
 * more than one ring only where the party sells. After a screen of its own that took the ring's place the menu is over;
 * one that has already seen to the picture (bit 7 of g.menu_action_what) leaves it as it is.
 */
static RingResult RingRunMember(void)
{
    enum { WAIT, FRAME, MOVE, BUTTONS, LOOK, RESTORE };
    static KEEP Step step;
    RingResult pressed;

    for (;;) {
        switch (step_at(&step)) {
        case WAIT:
            step_to(&step, FRAME);
            RingWait();
            return RING_WAITING;

        case FRAME:
            RingFrame();
            if (flow_leaving())
                return RING_WAITING;
            step_to(&step, MOVE);
            break;

        case MOVE:
            if (RingMove() == WAITING)
                return RING_WAITING;
            step_to(&step, LOOK);
            if (ring.motion == RING_AT_REST) {
                RingTakeEarlyPress();
                if (ring.menu == RING_MENU_CHARACTER || ring.menu == RING_MENU_SELL)
                    RingUpDown();
                RingTurn();
                step_to(&step, BUTTONS);
            }
            break;

        case BUTTONS:
            pressed = ring.menu == RING_MENU_CHARACTER ? RingButtonsMember() : RingButtons();
            if (pressed == RING_WAITING)
                return RING_WAITING;
            if (pressed == RING_LEFT) {
                step_end(&step);
                return RING_LEFT;
            }
            step_to(&step, LOOK);
            break;

        case LOOK:
            if (g.menu_action == ACTION_SCREEN) {
                if (g.menu_action_what & 0x80) {
                    RingForgetPad();
                    step_end(&step);
                    return RING_GOES_ON;
                }
                RingClearResult();
                ring.stays_open = false;
            }
            step_to(&step, ring.stays_open ? WAIT : RESTORE);
            break;

        case RESTORE:
            if (RingRestoreScreen() == WAITING)
                return RING_WAITING;
            step_end(&step);
            return RING_GOES_ON;
        }
    }
}

static KEEP Step open_now;              /* a Step, so that a new part of the game finds none open */

bool RingIsOpen(void) { return step_at(&open_now) != 0; }

static RingResult run_and_note(void)
{
    RingResult result = RingRunMember();

    step_to(&open_now, result == RING_WAITING);
    return result;
}

/*
 * @routine C0:6594 RingOpenMember
 * @routine C0:65D4 RingCloseReturn
 * WHAT IT DOES: Opens a character's ring menu and stays in it until it closes; then the icons of an exchange fly across.
 */
Progress RingOpenMember(bool upper_palettes, Actor *owner, Actor *opener)
{
    enum { BEGIN, PLACE, OPEN, RUN, SWAP };
    static KEEP Step step;

    for (;;) {
        switch (step_at(&step)) {
        case BEGIN:
            ring.menu = RING_MENU_CHARACTER;
            RingStart(upper_palettes);
            if (!RingFindMember(owner, opener))
                return step_end(&step);
            step_to(&step, PLACE);
            break;

        case PLACE:
            if (MenuShowPlace() == WAITING)
                return WAITING;
            step_to(&step, OPEN);
            break;

        case OPEN:
            if (RingOpen() == WAITING)
                return WAITING;
            step_to(&step, RUN);
            break;

        case RUN:
            switch (run_and_note()) {
            case RING_WAITING:
                return WAITING;
            case RING_LEFT:
                return step_end(&step);
            case RING_GOES_ON:
                step_to(&step, SWAP);
            }
            break;

        case SWAP:
            if (RingSwapFly() == WAITING)
                return WAITING;
            RingClose();
            return step_end(&step);
        }
    }
}

/*
 * @routine C0:662D RingShopClose
 * WHAT IT DOES: Ends a shop's menu: the characters' rings are left where they were before it.
 */
static void RingShopClose(void)
{
    for (int i = 0; i < HEROES; i++)
        ring.kind_left[i] = kinds_before[i];
    ring.items_left_at = items_before;
    RingClose();
}

/*
 * @routine C0:6624 RingShopRun
 * @routine C0:6627 RingShopOpenAndRun
 * WHAT IT DOES: Finds who guides a shop's menu, opens it and runs it until it closes. The smith's has the ring of weapons.
 */
static Progress RingShopRun(void)
{
    enum { BEGIN, OPEN, RUN };
    static KEEP Step step;

    switch (step_at(&step)) {
    case BEGIN:
        ShopRingFindCustomer();
        if (ring.menu == RING_MENU_FORGE)
            ring.kind = RING_WEAPONS;
        step_to(&step, OPEN);
        /* fall through */
    case OPEN:
        if (RingOpen() == WAITING)
            return WAITING;
        step_to(&step, RUN);
        break;
    }
    if (run_and_note() == RING_WAITING)
        return WAITING;
    RingShopClose();
    return step_end(&step);
}

/*
 * @routine C0:6617 RingShopBuy
 * WHAT IT DOES: The ring menu of a shop where the party buys.
 */
Progress RingShopBuy(bool upper_palettes, Actor *keeper, int shop)
{
    enum { BEGIN, RUN };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        RingStart(upper_palettes);
        ring.keeper = keeper;
        ring.menu = RING_MENU_BUY;
        g.shop_number = (u8)shop;
        step_to(&step, RUN);
    }
    return RingShopRun() == WAITING ? WAITING : step_end(&step);
}

/*
 * @routine C0:663E RingShopSell
 * WHAT IT DOES: The ring menu of a shop where the party sells. If the bags hold nothing it only closes again.
 * HOW: Original: the bags are looked at before the menu's kind is set, so what counts as nothing goes by the menu that was
 * open last: after a character's only the armour, after buying or the smith they are never empty. And when it closes at
 * once, the characters' rings are put back to where they were before an earlier menu.
 */
Progress RingShopSell(bool upper_palettes, Actor *keeper)
{
    enum { BEGIN, RUN };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        RingStart(upper_palettes);
        ring.keeper = keeper;
        if (RingAreBagsEmpty()) {
            RingShopClose();
            return step_end(&step);
        }
        ring.menu = RING_MENU_SELL;
        step_to(&step, RUN);
    }
    return RingShopRun() == WAITING ? WAITING : step_end(&step);
}

/*
 * @routine C0:6653 RingForge
 * WHAT IT DOES: The ring menu of the smith who tempers weapons.
 */
Progress RingForge(bool upper_palettes, Actor *smith)
{
    enum { BEGIN, RUN };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        RingStart(upper_palettes);
        ring.keeper = smith;
        ring.menu = RING_MENU_FORGE;
        ring.smith_entry = 0;
        step_to(&step, RUN);
    }
    return RingShopRun() == WAITING ? WAITING : step_end(&step);
}
