/*
 * controller_edit.c: the screen where the buttons are assigned, and the three players' setups.
 *
 * A setup: bits 0 and 1, set together, exchange the shoulder buttons; each of the upper six exchanges a pair of the four
 * round buttons (data.button_exchanges). Here these have the numbers 0 Y, 1 X, 2 B, 3 A, and each does one of
 * four things, the orders 0 to 3.
 */
#include "menu/controller_edit.h"

#include "data/data.h"
#include "input/controls.h"
#include "menu/menu_buttons.h"
#include "menu/menu_choice.h"
#include "menu/menu_setup.h"
#include "menu/menu_sprites.h"
#include "menu/menu_text.h"
#include "menu/menu_transfer.h"
#include "menu/text_choice.h"
#include "menu/window.h"
#include "system/state.h"
#include "system/language.h"

enum { HELP_CONTROLLER = 7, MAP_COLUMNS = 32 };
enum { ROUND_Y, ROUND_X, ROUND_B, ROUND_A, ROUND_BUTTONS, NO_BUTTON = ROUND_BUTTONS };
enum { ALL_ROUND = BUTTON_A | BUTTON_B | BUTTON_X | BUTTON_Y };
enum { SHOULDERS_EXCHANGED = 0x03, PAIRS = 6, SETTINGS = 24 };

/* the setups while one of the two screens is open, and as they were when it opened */
static KEEP u8 setups[PLAYERS], setups_before[PLAYERS];

typedef struct ButtonOrders { u8 of[ROUND_BUTTONS]; } ButtonOrders;
static KEEP ButtonOrders orders_shown;
static KEEP ButtonOrders orders_wanted; /* the same but that no two buttons have one order */
static KEEP ButtonOrders orders_before; /* as they were when a button was taken */
static KEEP int button_taken;           /* the round button that was held first; NO_BUTTON */

/* ---- the orders of the four buttons ---- */

/*
 * @routine C7:6E36 MenuDrawButtonOrders
 * WHAT IT DOES: Draws the four orders into their windows, in the colours that are there.
 */
static void draw_orders(void)
{
    const int INSIDE = MAP_COLUMNS + 1, CELLS = japanese ? 9 : 7, PALETTE_BITS = 0x1C00;

    for (int button = 0; button < ROUND_BUTTONS; button++) {
        u16 *cell = &g.menu_tilemap[g.choice_windows[button].cell + INSIDE];
        u16 tile = data.button_order_tiles[orders_shown.of[button]] | (*cell & PALETTE_BITS);

        for (int i = 0; i < CELLS; i++) {
            cell[i] = tile;
            cell[i + MAP_COLUMNS] = (u16)(tile + 2);
            tile += 4;
        }
    }
}

/*
 * @routine C7:6F39 MenuExchangeOrders
 * WHAT IT DOES: Works out what each button does with a setup.
 */
static ButtonOrders orders_of_setup(u8 setup)
{
    ButtonOrders orders = { { 0, 1, 2, 3 } };

    for (int pair = 0; pair < PAIRS; pair++) {
        if (setup & (4 << pair)) {
            u8 *first = &orders.of[data.button_exchanges[pair * 2]];
            u8 *second = &orders.of[data.button_exchanges[pair * 2 + 1]];
            u8 order = *second;

            *second = *first;
            *first = order;
        }
    }
    return orders;
}

/*
 * @routine C7:6DFC MenuShowButtonOrders
 * WHAT IT DOES: Works out what each of the four buttons does by the player's setup and draws it.
 */
static void show_orders(void)
{
    orders_shown = orders_of_setup(setups[g.menu_player]);
    draw_orders();
}

/*
 * @routine C7:6F29 MenuKeepOrders
 * WHAT IT DOES: Makes the orders shown the ones a new choice starts from.
 */
static void keep_orders(void)
{
    orders_wanted = orders_shown;
    orders_before = orders_shown;
}

/*
 * @routine C7:6E91 MenuTurnOrder
 * @routine C7:6E8B MenuTurnOrderOn
 * @routine C7:6E8F MenuTurnOrderBack
 * WHAT IT DOES: Gives the chosen button the next order or the one before; the button that had it gets the old one, which
 * is seen when the button is let go.
 * HOW: Starts each time from the orders as they were when the button was taken.
 */
static void turn_order(int step)
{
    int button = g.menu_choice;
    u8 order = (orders_shown.of[button] + step) & 3;    /* round through the four */
    int owner = 0;

    orders_shown.of[button] = order;
    orders_wanted = orders_before;
    while (orders_wanted.of[owner] != order)
        owner++;
    orders_wanted.of[owner] = orders_wanted.of[button];
    orders_wanted.of[button] = order;
    draw_orders();
    g.menu_map_changed = true;
    g.menu_setup_changed = true;
}

/*
 * @routine C7:6F15 MenuCompareOrders
 * WHAT IT DOES: Tells whether two sets of orders are the same.
 */
static bool same_orders(const ButtonOrders *one, const ButtonOrders *other)
{
    for (int i = 0; i < ROUND_BUTTONS; i++) {
        if (one->of[i] != other->of[i])
            return false;
    }
    return true;
}

/*
 * @routine C7:6ED6 MenuFindSetup
 * WHAT IT DOES: Finds the setup that gives the orders chosen, among those for the 24 ways to give four buttons four
 * orders, and stores it for the player. The bits for the shoulder buttons stay as they are.
 */
static void find_setup(void)
{
    u8 *setup = &setups[g.menu_player];

    for (int i = 0; i < SETTINGS; i++) {
        *setup = (*setup & SHOULDERS_EXCHANGED) | data.button_settings[i];
        orders_shown = orders_of_setup(*setup);
        if (same_orders(&orders_shown, &orders_wanted)) {
            keep_orders();
            return;
        }
    }
}

/* ---- the shoulder buttons ---- */

/*
 * @routine C7:6F74 MenuCrossShoulders
 * WHAT IT DOES: Exchanges the two shoulder buttons' cells on the screen.
 * HOW: Three cells from the upper left on against three from the lower right back, each turned over both ways.
 */
static void cross_shoulders(void)
{
    enum { UPPER = MAP_COLUMNS + 22, LOWER = 2 * MAP_COLUMNS + 24, CELLS = 3, TURNED_BOTH_WAYS = 0xC000 };

    for (int i = 0; i < CELLS; i++) {
        u16 *upper = &g.menu_tilemap[UPPER + i];
        u16 *lower = &g.menu_tilemap[LOWER - i];
        u16 kept = *upper;

        *upper = *lower ^ TURNED_BOTH_WAYS;
        *lower = kept ^ TURNED_BOTH_WAYS;
    }
    g.menu_map_changed = true;
}

/*
 * @routine C7:6E17 MenuDrawShoulders
 * WHAT IT DOES: Draws the shoulder buttons' part of the picture anew.
 */
static void draw_shoulders(void)
{
    WindowPieceSeven();
    if (setups[g.menu_player] & SHOULDERS_EXCHANGED)
        cross_shoulders();
}

/*
 * @routine C7:6F69 MenuExchangeShoulders
 * WHAT IT DOES: Exchanges what the player's two shoulder buttons do and shows it.
 */
static void exchange_shoulders(void)
{
    setups[g.menu_player] ^= SHOULDERS_EXCHANGED;
    cross_shoulders();
}

/* ---- the setups ---- */

/*
 * @routine C7:6FC2 MenuTakeSetups
 * WHAT IT DOES: Takes the three controller setups up for a menu.
 * HOW: Two copies, one to work on and one to go back to. The pads are read with the plain buttons as long as the menu is
 * open: only the two bits for the shoulder buttons stay in use.
 */
void MenuTakeSetups(void)
{
    for (int player = 0; player < PLAYERS; player++) {
        setups[player] = g.pad_layouts[player];
        setups_before[player] = g.pad_layouts[player];
        g.pad_layouts[player] &= SHOULDERS_EXCHANGED;
    }
}

/*
 * @routine C7:6FA7 MenuKeepSetups
 * WHAT IT DOES: Puts the three players' controller setups to use, and into the game's data that is saved.
 */
void MenuKeepSetups(void)
{
    for (int player = 0; player < PLAYERS; player++) {
        g.pad_layouts[player] = setups[player];
        g.pad_setups_chosen[player] = setups[player];
    }
}

/*
 * @routine C7:6FB7 MenuRestoreSetups
 * WHAT IT DOES: Takes back the three controller setups as they were when the screen opened.
 */
static void restore_setups(void)
{
    for (int player = 0; player < PLAYERS; player++)
        g.pad_layouts[player] = setups_before[player];
    MenuTakeSetups();
}

/*
 * @routine C7:6DAB MenuSetupController
 * WHAT IT DOES: Sets up the controller screen.
 */
void MenuSetupController(void)
{
    g.help_text = HELP_CONTROLLER;
    MenuTakeSetups();
    MenuDrawScreen();
    MenuSpritesHideAll();
    MenuSendSprites();
    MenuSetLitColors();
    show_orders();
    keep_orders();
    if (setups[g.menu_player] & SHOULDERS_EXCHANGED)
        cross_shoulders();
    MenuSendTileMap();
    g.menu_choice = 0;
    MenuFinishOpen();
    for (int player = 0; player < PLAYERS; player++)
        g.menu_pads_held_before[player] = 0;
    button_taken = NO_BUTTON;
    g.menu_setup_changed = false;
}

/* ---- the buttons ---- */

static u16 pad_now(void)
{
    return g.pads_held[g.menu_pad];
}
static u16 pad_before(void)
{
    return g.menu_pads_held_before[g.menu_pad];
}

/*
 * @routine C0:300C MenuControllerCancel
 * WHAT IT DOES: Select: undoes what was changed since the screen opened, or leaves when nothing was.
 */
void MenuControllerCancel(void)
{
    if (!g.menu_setup_changed) {
        MenuPlainLeave();
        return;
    }
    g.menu_setup_changed = false;
    MenuSoundCancel();
    restore_setups();
    show_orders();
    draw_shoulders();
    keep_orders();
    g.menu_map_changed = true;
}

/*
 * @routine C0:302F MenuControllerSet
 * WHAT IT DOES: Start: puts the setups to use, and on a fresh press leaves the screen.
 */
void MenuControllerSet(void)
{
    MenuKeepSetups();
    if (!MenuPadSameAsBefore())
        g.menu_leave = true;
}

/*
 * @routine C0:314B MenuControllerTurn
 * WHAT IT DOES: Left or right, newly pressed while a round button is held: turns that button's order.
 */
static void turn_held_button(void)
{
    if (MenuPadSameAsBefore())
        return;
    if (pad_now() & BUTTON_RIGHT) {
        turn_order(1);
        MenuSoundCursor();
    }
    if (pad_now() & BUTTON_LEFT) {
        turn_order(-1);
        MenuSoundCursor();
    }
}

/*
 * @routine C0:30CA MenuControllerHoldButton
 * WHAT IT DOES: Lights the window of a round button that is held by itself and lets left and right turn its order. The
 * first button held counts until all are let go.
 */
static void hold_button(u16 mask, int button)
{
    if ((pad_now() & ALL_ROUND) != mask)
        return;
    if (button_taken == NO_BUTTON)
        button_taken = button;
    if (button != button_taken)
        return;
    if (!g.menu_button_lit) {
        g.menu_button_lit = true;
        MenuSoundCursor();
        g.menu_choice = (u8)button;
    }
    MenuMarkChoice();
    turn_held_button();
}

/*
 * @routine C0:3078 MenuControllerHoldA
 * WHAT IT DOES: A: picks the A button.
 */
void MenuControllerHoldA(void)
{
    hold_button(BUTTON_A, ROUND_A);
}

/*
 * @routine C0:308D MenuControllerHoldB
 * WHAT IT DOES: B: picks the B button.
 */
void MenuControllerHoldB(void)
{
    hold_button(BUTTON_B, ROUND_B);
}

/*
 * @routine C0:30A2 MenuControllerHoldX
 * WHAT IT DOES: X: picks the X button.
 */
void MenuControllerHoldX(void)
{
    hold_button(BUTTON_X, ROUND_X);
}

/*
 * @routine C0:30B7 MenuControllerHoldY
 * WHAT IT DOES: Y: picks the Y button.
 */
void MenuControllerHoldY(void)
{
    hold_button(BUTTON_Y, ROUND_Y);
}

/*
 * @routine C0:30FF MenuControllerRelease
 * WHAT IT DOES: No button held: at the first look after a round button was let go, ends the choice and shows
 * what each button does now.
 */
void MenuControllerRelease(void)
{
    if (pad_now() != 0 || !(pad_before() & ALL_ROUND))
        return;
    MenuSoundConfirm();
    MenuUnmarkChoice();
    find_setup();
    show_orders();
    button_taken = NO_BUTTON;
    g.menu_map_changed = true;
    g.menu_button_lit = false;
}

void MenuControllerTurn(int button)
{
    g.menu_choice = (u8)button;
    MenuSoundConfirm();
    turn_order(1);
    find_setup();
    show_orders();
}

void MenuControllerCross(void)
{
    MenuSoundConfirm();
    exchange_shoulders();
    g.menu_setup_changed = true;
}

void MenuControllerLeaveAsBefore(void)
{
    restore_setups();
    MenuKeepSetups();
    g.menu_leave = true;
}

/*
 * @routine C0:3134 MenuControllerShoulder
 * WHAT IT DOES: L or R: exchanges what the shoulder buttons do, when a change among A, X, L and R was seen.
 */
void MenuControllerShoulder(void)
{
    enum { FIRST_FOUR = BUTTON_A | BUTTON_X | BUTTON_L | BUTTON_R };

    if ((pad_now() & FIRST_FOUR) == (pad_before() & FIRST_FOUR))
        return;
    MenuControllerCross();
}
