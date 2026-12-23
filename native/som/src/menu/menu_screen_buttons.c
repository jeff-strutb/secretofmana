/* menu_screen_buttons.c: what the buttons do on the menu's file, status, skill and action grid screens. */
#include "menu/menu_buttons.h"

#include "menu/action_grid.h"
#include "menu/menu_screens.h"
#include "menu/menu_sprites.h"
#include "menu/start_screen.h"
#include "menu/status_screen.h"
#include "menu/text_choice.h"
#include "save/save.h"
#include "system/state.h"

enum { GRID_COLUMNS = 4, GRID_LAST = 15 };

/*
 * @routine C0:325A MenuPadSameAsBefore
 * @routine C0:3269 MenuPadOffset
 * WHAT IT DOES: Says whether B, Y, Select, Start and the directions are as they were at the last look.
 */
bool MenuPadSameAsBefore(void)
{
    enum { WITHOUT_A_X_L_R = 0xFF00 };

    return ((g.pads_held[g.menu_pad] ^ g.menu_pads_held_before[g.menu_pad]) & WITHOUT_A_X_L_R) == 0;
}

/*
 * @routine C0:305A MenuPlainLeave
 * WHAT IT DOES: Y or Select on the save file and status screens, and the way out for others: leaves the screen.
 */
void MenuPlainLeave(void)
{
    if (MenuPadSameAsBefore())
        return;
    g.menu_leave = true;
    g.menu_charge_chosen = false;
}

/* ---- the files ---- */

/*
 * @routine C0:2EA2 SaveConfirmCancel
 * WHAT IT DOES: Y or Select on the screen that asks before a file is saved over: back to the list of files, with the cursor
 * on the same one.
 */
void SaveConfirmCancel(void)
{
    if (MenuPadSameAsBefore())
        return;
    g.menu_next_screen = MENU_SCREEN_SAVE_FILE;
    save_set_last_slot(g.menu_choice);
    g.menu_leave = true;
    MenuSoundCancel();
}

/*
 * @routine C0:2EBC SaveLoadFileTake
 * WHAT IT DOES: B or Start on the screen for loading a file: goes on with the chosen file.
 * HOW: If it has no good copy a new game is begun instead, as if the first choice of the game select screen had been taken.
 */
void SaveLoadFileTake(void)
{
    if (MenuPadSameAsBefore())
        return;
    if (SaveLoadSlot(g.menu_choice)) {
        g.menu_leave = true;
    } else {
        g.menu_choice = START_NEW;
        SaveStartNewGame();
    }
}

/*
 * @routine C0:306A MenuLoadFileCancel
 * WHAT IT DOES: Y or Select on the screen for loading a file: back to the choice of a new or a saved game. The press need
 * not be fresh.
 */
void MenuLoadFileCancel(void)
{
    g.menu_next_screen = MENU_SCREEN_GAME_SELECT;
    MenuSoundCancel();
    g.menu_leave = true;
}

/* ---- the status ---- */

/*
 * @routine C7:6BC7 MenuNextMember
 * WHAT IT DOES: Goes on to the next of the three characters; after the last comes the first.
 */
static int next_member(int member)
{
    return (member + 1) % HEROES;
}

void MenuStatusOf(int member)
{
    g.menu_character = (u8)member;
    g.menu_next_screen = MENU_SCREEN_STATUS;
    MenuSoundConfirm();
    g.menu_leave = true;
}

/*
 * @routine C0:2EE0 MenuStatusNextMember
 * WHAT IT DOES: B or Start on the status screen: shows the next character of the party. With nobody else there nothing
 * happens.
 */
void MenuStatusNextMember(void)
{
    int member = next_member(g.menu_character);

    if (MenuPadSameAsBefore())
        return;
    if (!MenuIsMemberThere(member)) {
        member = next_member(member);
        if (!MenuIsMemberThere(member))
            return;
    }
    MenuStatusOf(member);
}

/* ---- the action grid ---- */

/*
 * @routine C0:2F15 MenuActionGridTake
 * WHAT IT DOES: B or Start on the action grid: first settles the square, then the charge. The second press stores both and
 * leaves the screen.
 */
void MenuActionGridTake(void)
{
    if (MenuPadSameAsBefore())
        return;
    if (!g.menu_charge_chosen) {
        MenuSoundConfirm();
        MenuCursorShow();
        MenuShowChargeHelp();
        g.menu_charge_chosen = true;
    } else {
        MenuStoreActionGrid();
        g.menu_leave = true;
        g.menu_charge_chosen = false;
    }
}

/*
 * @routine C0:3043 MenuActionGridCancel
 * WHAT IT DOES: Y or Select on the action grid: back from the charge to the grid, or off the screen. The press need not be
 * fresh for the first of the two.
 */
void MenuActionGridCancel(void)
{
    if (!g.menu_charge_chosen) {
        MenuPlainLeave();
        return;
    }
    MenuCursorShow();
    g.menu_charge_chosen = false;
    MenuSoundCancel();
    MenuShowGridHelp();
}

/* Puts the character on a square; behind the last comes the first. */
void MenuGridGoTo(int square)
{
    g.action_grid_square = square & GRID_LAST;
    MenuShowMember();
    g.menu_sprites_changed = true;
}

/* The square above: from the top row the bottom of the column to the left, from the first square the last. */
static int square_above(int square)
{
    if (square >= GRID_COLUMNS)
        return square - GRID_COLUMNS;
    return square == 0 ? GRID_LAST : square + GRID_LAST - GRID_COLUMNS;
}

/* The square below: from the bottom row the top of the column to the right, from the last square the first. */
static int square_below(int square)
{
    if (square + GRID_COLUMNS <= GRID_LAST)
        return square + GRID_COLUMNS;
    return square == GRID_LAST ? 0 : square - GRID_LAST + GRID_COLUMNS;
}

void MenuChargeGoTo(int charge)
{
    g.menu_choice = (u8)charge;
    MenuPlaceChargeCursor();
}

/*
 * @routine C0:2F41 MenuActionGridUp
 * WHAT IT DOES: Up on the action grid: one square up, or one charge back, from the first to the last.
 */
void MenuActionGridUp(void)
{
    if (MenuPadSameAsBefore())
        return;
    MenuSoundCursor();
    if (!g.menu_charge_chosen)
        MenuGridGoTo(square_above(g.action_grid_square));
    else
        MenuChargeGoTo(g.menu_choice == 0 ? g.menu_choice_count - 1 : g.menu_choice - 1);
}

/*
 * @routine C0:2F83 MenuActionGridDown
 * WHAT IT DOES: Down on the action grid: one square down, or one charge on, from the last to the first.
 */
void MenuActionGridDown(void)
{
    if (MenuPadSameAsBefore())
        return;
    MenuSoundCursor();
    if (!g.menu_charge_chosen)
        MenuGridGoTo(square_below(g.action_grid_square));
    else
        MenuChargeGoTo(g.menu_choice + 1 == g.menu_choice_count ? 0 : g.menu_choice + 1);
}

/*
 * @routine C0:2FC8 MenuActionGridLeft
 * WHAT IT DOES: Left on the action grid: one square back, from the first to the last. Nothing while the charge is chosen.
 */
void MenuActionGridLeft(void)
{
    if (MenuPadSameAsBefore() || g.menu_charge_chosen)
        return;
    MenuGridGoTo(g.action_grid_square - 1);
    MenuSoundCursor();
}

/*
 * @routine C0:2FEA MenuActionGridRight
 * WHAT IT DOES: Right on the action grid: one square on, from the last to the first. Nothing while the charge is chosen.
 */
void MenuActionGridRight(void)
{
    if (MenuPadSameAsBefore() || g.menu_charge_chosen)
        return;
    MenuGridGoTo(g.action_grid_square + 1);
    MenuSoundCursor();
}

/* ---- the skills ---- */

/*
 * @routine C0:317E MenuSkillsLeave
 * WHAT IT DOES: Y or Select on the two skill screens: leaves them. The press need not be fresh.
 */
void MenuSkillsLeave(void)
{
    g.menu_grid_lit = false;
    g.menu_skills_started = false;
    g.menu_leave = true;
}
