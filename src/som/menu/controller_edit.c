/* The controller screen: what the four round buttons and the shoulder buttons do. */
#include "som.h"

enum {
    HELP_CONTROLLER = 7,
    BUTTONS = 4, SHOULDERS = 0x03, NO_BUTTON = 4,
    BUTTON_LIT = 0x80,                          /* $A212 */
    SEND_MAP = 0x02                             /* $A20A */
};

/*
 * @routine C7:6DAB MenuSetupController
 * WHAT IT DOES: Sets up the controller screen.
 * HOW: Puts the setups aside, draws the screen, the four orders by the player's setup and, if the shoulder
 * buttons are exchanged, their picture so. The pads' last looks and the button held are cleared.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the last drawing leaves it.
 */
u16 MenuSetupController(void)
{
    wr8(help_text, HELP_CONTROLLER);
    MenuTakeSetups();
    MenuDrawScreenFar();
    (void)MenuSpritesHideAllFar();
    MenuSendSpritesFar();
    MenuSetLitColors();
    u16 left = MenuShowButtonOrders();
    MenuKeepOrders();
    if (rd8(letters_or_pad_setups + rd16(menu_player)) & SHOULDERS) {
        left = MenuCrossShoulders();
    }
    MenuSendTileMapFar();
    wr8(menu_choice, 0);
    wr8(text_line, 0);
    MenuFinishOpenFar();
    for (u16 i = 6; i != 0; i--) {
        wr8(menu_screen + i, 0);
    }
    wr8(choice_columns + 1, NO_BUTTON);
    clear8(menu_state, BUTTON_LIT);
    return left;
}

/*
 * @routine C7:6DFC MenuShowButtonOrders
 * WHAT IT DOES: Works out what each of the four buttons does by the player's setup and draws it.
 * HOW: Starts from the plain order 0 to 3 at $7E:9C00 and makes the exchanges the upper six bits ask for.
 * WAITS: no.
 * Entry: nothing. Exit: Y, 0 from the drawing.
 */
u16 MenuShowButtonOrders(void)
{
    for (u16 i = BUTTONS; i != 0; i--) {
        wr8(window_map_from_one + i, (u8)(i - 1));
    }
    MenuExchangeOrders(rd8(letters_or_pad_setups + rd16(menu_player)) >> 2);
    return MenuDrawButtonOrders();
}

/*
 * @routine C7:6E17 MenuDrawShoulders
 * WHAT IT DOES: Draws the shoulder buttons' part of the picture anew.
 * HOW: The window piece from its list in bank C7, then the exchange if the setup has it.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the last drawing leaves it.
 */
u16 MenuDrawShoulders(void)
{
    enum { SHOULDER_PIECE = VER(0x75D2, 0x750C) };

    wr8(piece_attributes, 0);
    u16 left = WindowPieceSevenFar(SHOULDER_PIECE);
    if (rd8(letters_or_pad_setups + rd16(menu_player)) & SHOULDERS) {
        left = MenuCrossShoulders();
    }
    return left;
}

/*
 * @routine C7:6E36 MenuDrawButtonOrders
 * WHAT IT DOES: Draws the four orders into their windows.
 * HOW: An order's first tile comes from a table, the window's place from the list at $7E:A1E0. The colors
 * of the cell that is there are kept. Two rows of 7 cells, 9 in the Japanese version.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the count of the last loop: 0.
 */
u16 MenuDrawButtonOrders(void)
{
    enum { INSIDE = 0x0042, ORDER_CELLS = VER(7, 9), COLOR_BITS = 0x1C00 };

    wr16(menu_count_inner, 0);
    do {
        u16 button = rd16(menu_count_inner);
        u16 cell = (u16)(rd16(choice_windows + (u16)(button * 4)) + INSIDE);
        button = rd16(menu_count_inner);
        u16 order = rd16(window_map + button) & 0x00FF;
        u16 tile = rd16(button_order_tiles + order * 2u);
        wr16(menu_scratch, rd16(menu_tilemap + cell) & COLOR_BITS);
        tile |= rd16(menu_scratch);
        for (int n = 0; n < ORDER_CELLS; n++) {
            wr16(menu_tilemap + cell, tile);
            tile += 2;
            wr16(menu_tilemap + 64 + cell, tile);
            tile += 2;
            cell += 2;
        }
        inc16(menu_count_inner);
    } while (rd16(menu_count_inner) != BUTTONS);
    return 0;
}

/*
 * @routine C7:6E8B MenuTurnOrderOn
 * WHAT IT DOES: Gives the chosen button the next order.
 * HOW: One step up, through the shared routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTurnOrderOn(void)
{
    MenuTurnOrder(1);
}

/*
 * @routine C7:6E8F MenuTurnOrderBack
 * WHAT IT DOES: Gives the chosen button the order before.
 * HOW: One step down, through the shared routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTurnOrderBack(void)
{
    MenuTurnOrder(0xFF);
}

/*
 * @routine C7:6E91 MenuTurnOrder
 * WHAT IT DOES: Changes the chosen button's order; the button that had the new one gets its old one.
 * HOW: Starts each time from the orders as they were when the button was taken ($7E:9C08) and works on the
 * copy at $9C04. The order drawn is the one at $9C00, which goes round through 0 to 3.
 * WAITS: no.
 * Entry: 1 or -1. Exit: nothing.
 */
void MenuTurnOrder(u8 step)
{
    wr8(menu_count_rows, step);
    for (u16 i = BUTTONS; i != 0; i--) {
        wr8(window_map + 3 + i, rd8(window_map + 7 + i));
    }
    u16 button = rd8(menu_choice);
    u8 order = rd8(window_map + button);
    order = (u8)(order + rd8(menu_count_rows)) & 0x03;
    wr8(window_map + button, order);
    u16 owner = 0;
    while (rd8(window_map + 4 + owner) != order) {
        owner++;
    }
    wr8(window_map + 4 + owner, rd8(window_map + 4 + button));
    wr8(window_map + 4 + button, order);
    (void)MenuDrawButtonOrders();
    set8(menu_flags, SEND_MAP);
    set8(menu_state, BUTTON_LIT);
}

/*
 * @routine C7:6ED6 MenuFindSetup
 * WHAT IT DOES: Finds the setup that gives the orders chosen and stores it for the player.
 * HOW: There are 24 ways to give four buttons four orders. It tries the table's settings one by one, draws
 * each, and stops when the orders come out as those at $7E:9C04; these are then the ones to start from.
 * The two bits for the shoulder buttons stay as they are.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFindSetup(void)
{
    enum { SETTINGS = 24 };
    bool found;

    wr16(menu_third_work_word, 0);
    wr8(piece_attributes, SETTINGS);
    do {
        if (rd8(piece_attributes) == 0) {
            return;
        }
        u16 next = rd16(menu_third_work_word);
        wr8(pad_setup_bits, rd8(button_settings + next));
        wr16(menu_third_work_word, (u16)(next + 1));
        u32 setup = letters_or_pad_setups + rd16(menu_player);
        u8 bits = rd8(setup) & SHOULDERS;
        bits |= rd8(pad_setup_bits);
        wr8(setup, bits);
        (void)MenuShowButtonOrders();
        found = MenuCompareOrders();
        dec8(piece_attributes);
    } while (!found);
    MenuKeepOrders();
}

/*
 * @routine C7:6F15 MenuCompareOrders
 * WHAT IT DOES: Tells whether the setup's orders are the ones chosen.
 * HOW: Four bytes at $7E:9C00 against those at $9C04.
 * WAITS: no.
 * Entry: nothing. Exit: true if they are the same.
 */
bool MenuCompareOrders(void)
{
    for (u16 i = 0; i < BUTTONS; i++) {
        u8 order = rd8(window_map + i);
        if (order != rd8(window_map + 4 + i)) {
            return false;
        }
    }
    return true;
}

/*
 * @routine C7:6F29 MenuKeepOrders
 * WHAT IT DOES: Makes the orders shown the ones a new choice starts from.
 * HOW: Four bytes from $7E:9C00 to $9C04, the choice, and to $9C08, the start.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuKeepOrders(void)
{
    for (u16 i = BUTTONS; i != 0; i--) {
        u8 order = rd8(window_map_from_one + i);
        wr8(window_map + 3 + i, order);
        wr8(window_map + 7 + i, order);
    }
}

/*
 * @routine C7:6F39 MenuExchangeOrders
 * WHAT IT DOES: Makes the exchanges of a setup on the four orders at $7E:9C00.
 * HOW: Each bit, from the lowest, exchanges the pair of buttons a table names. The table has six pairs; the
 * seventh round never finds a bit, since the setup's byte came moved down by two.
 * WAITS: no.
 * Entry: the setup's upper six bits, moved down. Exit: nothing.
 */
void MenuExchangeOrders(u8 exchanges)
{
    for (u16 pair = 0; pair != 7; pair++) {
        if (exchanges & 1) {
            u16 first = rd8(button_exchanges + pair * 2u);
            u16 second = rd8(button_exchanges + 1 + pair * 2u);
            u8 order = rd8(window_map + second);
            wr8(window_map + second, rd8(window_map + first));
            wr8(window_map + first, order);
        }
        exchanges >>= 1;
    }
}

/*
 * @routine C7:6F69 MenuExchangeShoulders
 * WHAT IT DOES: Exchanges what the player's two shoulder buttons do and shows it.
 * HOW: Turns both low bits of the setup over and runs on into the drawing.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the drawing leaves it.
 */
u16 MenuExchangeShoulders(void)
{
    u32 setup = letters_or_pad_setups + rd16(menu_player);

    wr8(setup, rd8(setup) ^ SHOULDERS);
    return MenuCrossShoulders();
}

/*
 * @routine C7:6F74 MenuCrossShoulders
 * WHAT IT DOES: Exchanges the two shoulder buttons' cells on the screen.
 * HOW: Three cells from the upper left on against three from the lower right back, each turned over both
 * ways. Asks for the map to be sent.
 * WAITS: no.
 * Entry: nothing. Exit: Y, one cell before the last one on the lower side.
 */
u16 MenuCrossShoulders(void)
{
    enum { UPPER = 0x006C, LOWER = 0x00B0, CELLS = 3, TURNED_BOTH_WAYS = 0xC000 };
    u16 upper = UPPER;
    u16 lower = LOWER;

    wr16(menu_count_inner, CELLS);
    do {
        u16 kept = rd16(menu_tilemap + upper);
        wr16(menu_tilemap + upper, rd16(menu_tilemap + lower) ^ TURNED_BOTH_WAYS);
        wr16(menu_tilemap + lower, kept ^ TURNED_BOTH_WAYS);
        upper += 2;
        lower -= 2;
    } while (dec16(menu_count_inner) != 0);
    set8(menu_flags, SEND_MAP);
    return lower;
}

/*
 * @routine C7:6FA7 MenuKeepSetups
 * WHAT IT DOES: Puts the three players' controller setups to use.
 * HOW: Copies them to where the pads' reading looks and to the game's data that is saved.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuKeepSetups(void)
{
    for (u16 player = 3; player != 0; player--) {
        u8 setup = rd8(menu_blink_colour + 1 + player);
        wr8(DP(pad_layouts_from_one, player), setup);
        wr8(party_money + 2 + player, setup);
    }
}

/*
 * @routine C7:6FB7 MenuRestoreSetups
 * WHAT IT DOES: Takes back the three controller setups as they were when the screen opened.
 * HOW: Copies them to where the pads' reading looks, then runs on into the routine that takes them up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuRestoreSetups(void)
{
    for (u16 player = 3; player != 0; player--) {
        wr8(DP(pad_layouts_from_one, player), rd8(letters_or_pad_setups + 7 + player));
    }
    MenuTakeSetups();
}

/*
 * @routine C7:6FC2 MenuTakeSetups
 * WHAT IT DOES: Takes the three controller setups up for a menu.
 * HOW: Two copies, one to work on and one to go back to. The pads are read with the plain buttons as long
 * as the menu is open: only the two bits for the shoulder buttons stay in use.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTakeSetups(void)
{
    for (u16 player = 3; player != 0; player--) {
        u8 setup = rd8(DP(pad_layouts_from_one, player));
        wr8(menu_blink_colour + 1 + player, setup);
        wr8(letters_or_pad_setups + 7 + player, setup);
        wr8(DP(pad_layouts_from_one, player), setup & SHOULDERS);
    }
}
