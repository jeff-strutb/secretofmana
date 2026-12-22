/* What the buttons do on the menu's file, status, skill and action grid screens. */
#include "som.h"

/* The routines here stand in the table that has one row for each button and one column for
   each screen; most of them act only when the button was not yet held at the last look. */

enum {
    /* menu flags, $A20A */
    LEAVE_SCREEN = 0x01,
    SEND_SPRITES = 0x04,
    GRID_ACTIVE = 0x40,
    /* menu state, $A212 */
    NO_GOOD_FILE = 0x04,
    SKILLS_STARTED = 0x08,
    CHARGE_CHOICE = 0x20,
    /* screens */
    SCREEN_GAME_SELECT = 0,
    SCREEN_SAVE_FILE = 1,
    SCREEN_STATUS = 7,
    SCREENS = 11,
    /* the action grid is 4 by 4 */
    GRID_COLUMN = 4,
    GRID_LAST = 15
};

/*
 * @routine C0:2EA2 SaveConfirmCancel
 * WHAT IT DOES: Y or Select on the screen that asks before a file is saved over: back to the list of files.
 * HOW: On a fresh press the next screen is 1, the file the cursor was on is remembered in the
 * cartridge, the leave flag is set and the cancel sound plays.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y, the sound's if it played.
 */
u16 SaveConfirmCancel(u16 y)
{
    if (!MenuPadSameAsBefore()) {
        wr8(menu_next_screen, SCREEN_SAVE_FILE);
        wr8(saved_last_file, rd8(menu_choice));
        set8(menu_flags, LEAVE_SCREEN);
        y = MenuSoundCancel().y;
    }
    return y;
}

/*
 * @routine C0:2EBC SaveLoadFileTake
 * WHAT IT DOES: B or Start on the screen for loading a file: goes on with the chosen file.
 * HOW: On a fresh press the file is loaded. If it had no good copy a new game is begun instead, as if
 * the first choice of the game select screen had been taken; else the screen is left. The mark for a
 * file without a good copy is taken away in any case, pressed or not.
 * WAITS: as loading does.
 * Entry: Y, handed through. Exit: Y as the last routine leaves it.
 */
u16 SaveLoadFileTake(u16 y)
{
    if (!MenuPadSameAsBefore()) {
        y = SaveLoadSlot(y);
        if (rd8(menu_state) & NO_GOOD_FILE) {
            wr8(menu_choice, 0);
            y = SaveStartNewGame();
        } else {
            set8(menu_flags, LEAVE_SCREEN);
        }
    }
    clear8(menu_state, NO_GOOD_FILE);
    return y;
}

/*
 * @routine C0:2EE0 MenuStatusNextMember
 * WHAT IT DOES: B or Start on the status screen: shows the next character of the party.
 * HOW: On a fresh press it tries the two characters after the one shown, round from the third to the
 * first, and takes the first that is in the party. Then the status screen is opened anew for him. With
 * nobody else there nothing happens.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; Y is kept.
 */
void MenuStatusNextMember(void)
{
    u8 member;

    if (MenuPadSameAsBefore()) {
        return;
    }
    member = MenuNextMember(rd8(menu_character));
    if (!MenuIsMemberThere(member)) {
        member = MenuNextMember(member);
        if (!MenuIsMemberThere(member)) {
            return;
        }
    }
    wr8(menu_character, member);
    wr8(menu_next_screen, SCREEN_STATUS);
    (void)MenuSoundConfirm();
    set8(menu_flags, LEAVE_SCREEN);
}

/*
 * @routine C0:2F15 MenuActionGridTake
 * WHAT IT DOES: B or Start on the action grid: first settles the place on the grid, then the charge.
 * HOW: The first press shows the cursor steadily and turns to the charge gauge (bit $20 of the menu
 * state). The second stores both settings with the character and leaves the screen.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y as the last routine leaves it.
 */
u16 MenuActionGridTake(u16 y)
{
    if (MenuPadSameAsBefore()) {
        return y;
    }
    if (!(rd8(menu_state) & CHARGE_CHOICE)) {
        (void)MenuSoundConfirm();
        y = MenuCursorShow();
        MenuShowChargeHelp();
        set8(menu_state, CHARGE_CHOICE);
    } else {
        y = MenuStoreActionGrid();
        set8(menu_flags, LEAVE_SCREEN);
        clear8(menu_state, CHARGE_CHOICE);
    }
    return y;
}

/* Puts the grid's cursor on a square and has the sprites sent. */
static u16 grid_go_to(u8 square)
{
    u16 y;

    wr8(number_digits, square & GRID_LAST);
    y = MenuShowMember();
    set8(menu_flags, SEND_SPRITES);
    return y;
}

/* Puts the charge gauge's frame on a level. */
static u16 charge_go_to(u8 level)
{
    wr8(menu_choice, level);
    MenuPlaceChargeCursor();
    return NameEntryPlaceFrame();
}

/*
 * @routine C0:2F41 MenuActionGridUp
 * WHAT IT DOES: Up on the action grid: one square up, or one charge level back.
 * HOW: On the grid a square up is four less; from the top row the cursor goes to the bottom of the
 * column to the left, and from the first square to the last. While the charge is being chosen the
 * level goes down by one, from the first to the last.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y as the last routine leaves it.
 */
u16 MenuActionGridUp(u16 y)
{
    if (MenuPadSameAsBefore()) {
        return y;
    }
    (void)MenuSoundCursor();
    if (!(rd8(menu_state) & CHARGE_CHOICE)) {
        u8 square = rd8(number_digits);

        if (square >= GRID_COLUMN) {
            square = (u8)(square - GRID_COLUMN);
        } else if (square != 0) {
            square = (u8)(square - GRID_COLUMN - 1);
        } else {
            square = 0xFF;
        }
        y = grid_go_to(square);
    } else {
        u8 level = (u8)(rd8(menu_choice) - 1);

        if (level == 0xFF) {
            level = (u8)(rd8(menu_choice_count) - 1);
        }
        y = charge_go_to(level);
    }
    return y;
}

/*
 * @routine C0:2F83 MenuActionGridDown
 * WHAT IT DOES: Down on the action grid: one square down, or one charge level on.
 * HOW: The mirror image of the way up: four more, from the bottom row to the top of the column to the
 * right, from the last square to the first; the charge level goes up by one, from the last to the first.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y as the last routine leaves it.
 */
u16 MenuActionGridDown(u16 y)
{
    if (MenuPadSameAsBefore()) {
        return y;
    }
    (void)MenuSoundCursor();
    if (!(rd8(menu_state) & CHARGE_CHOICE)) {
        u8 square = rd8(number_digits);

        if (square != GRID_LAST) {
            square = (u8)(square + GRID_COLUMN);
            if (square > GRID_LAST) {
                square++;
            }
        } else {
            square++;
        }
        y = grid_go_to(square);
    } else {
        u8 level = (u8)(rd8(menu_choice) + 1);

        if (level == rd8(menu_choice_count)) {
            level = 0;
        }
        y = charge_go_to(level);
    }
    return y;
}

/*
 * @routine C0:2FC8 MenuActionGridLeft
 * WHAT IT DOES: Left on the action grid: one square back, from the first to the last.
 * HOW: Only on a fresh press and only while the place on the grid is being chosen.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y as the last routine leaves it.
 */
u16 MenuActionGridLeft(u16 y)
{
    if (MenuPadSameAsBefore() || (rd8(menu_state) & CHARGE_CHOICE)) {
        return y;
    }
    (void)grid_go_to((u8)(rd8(number_digits) - 1));
    return MenuSoundCursor();
}

/*
 * @routine C0:2FEA MenuActionGridRight
 * WHAT IT DOES: Right on the action grid: one square on, from the last to the first.
 * HOW: Only on a fresh press and only while the place on the grid is being chosen.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y as the last routine leaves it.
 */
u16 MenuActionGridRight(u16 y)
{
    if (MenuPadSameAsBefore() || (rd8(menu_state) & CHARGE_CHOICE)) {
        return y;
    }
    (void)grid_go_to((u8)(rd8(number_digits) + 1));
    return MenuSoundCursor();
}

/*
 * @routine C0:3043 MenuActionGridCancel
 * WHAT IT DOES: Y or Select on the action grid: back from the charge to the grid, or off the screen.
 * HOW: While the charge is being chosen the cursor is shown, the mode bit taken away, the cancel sound
 * played and the gauge drawn as not chosen; else it is the plain way out. The press need not be fresh
 * for the first of the two.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y, the sound's if it played.
 */
u16 MenuActionGridCancel(u16 y)
{
    if (!(rd8(menu_state) & CHARGE_CHOICE)) {
        MenuPlainLeave();
        return y;
    }
    (void)MenuCursorShow();
    clear8(menu_state, CHARGE_CHOICE);
    y = MenuSoundCancel().y;
    MenuShowGridHelp();
    return y;
}

/*
 * @routine C0:305A MenuPlainLeave
 * WHAT IT DOES: Y or Select on the save file and status screens, and the way out for others: leaves the
 * screen.
 * HOW: On a fresh press sets the leave flag and takes away the mark that a charge was being chosen.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPlainLeave(void)
{
    if (!MenuPadSameAsBefore()) {
        set8(menu_flags, LEAVE_SCREEN);
        clear8(menu_state, CHARGE_CHOICE);
    }
}

/*
 * @routine C0:306A MenuLoadFileCancel
 * WHAT IT DOES: Y or Select on the screen for loading a file: back to the choice of a new or a saved game.
 * HOW: Names screen 0 as the next one, plays the cancel sound and sets the leave flag; the press need
 * not be fresh.
 * WAITS: no.
 * Entry: nothing. Exit: the sound's Y.
 */
u16 MenuLoadFileCancel(void)
{
    u16 y;

    wr8(menu_next_screen, SCREEN_GAME_SELECT);
    y = MenuSoundCancel().y;
    set8(menu_flags, LEAVE_SCREEN);
    return y;
}

/*
 * @routine C0:317E MenuSkillsLeave
 * WHAT IT DOES: Y or Select on the two skill screens: leaves them.
 * HOW: Takes away the two marks of the lit grid of skills and sets the leave flag.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsLeave(void)
{
    clear8(menu_flags, GRID_ACTIVE);
    clear8(menu_state, SKILLS_STARTED);
    set8(menu_flags, LEAVE_SCREEN);
}

/* The offset of the menu's pad in the tables of pads. */
static u16 pad_offset(void)
{
    return (u8)(rd8(menu_pad) << 1);
}

/*
 * @routine C0:325A MenuPadSameAsBefore
 * WHAT IT DOES: Says whether B, Y, Select, Start and the directions are as they were at the last look.
 * HOW: Compares that half of the menu's pad with the copy kept from the last look.
 * WAITS: no.
 * Entry: nothing. Exit: true if nothing changed.
 */
bool MenuPadSameAsBefore(void)
{
    u16 pad = pad_offset();
    u8 now = rd8(DP(pads_held + 1, pad));

    return now == rd8(menu_pads_held_before + 1 + pad);
}

/*
 * @routine C0:3269 MenuPadOffset
 * WHAT IT DOES: Gives the offset of the pad that opened the menu.
 * HOW: Two bytes a pad.
 * WAITS: no.
 * Entry: nothing. Exit: the offset, 0, 2 or 4.
 */
u16 MenuPadOffset(void)
{
    return pad_offset();
}

/*
 * @routine C0:3275 MenuButtonTablePlace
 * WHAT IT DOES: Finds the routine for the button being looked at on the open screen.
 * HOW: The table has a row for each button and eleven screens in a row, two bytes each. The button's
 * number is taken times eight and added three times more, then the screen. The carry of each sum goes into
 * the next one, which with the table's few buttons is always 0.
 * WAITS: no.
 * Entry: nothing. Exit: the byte offset in the table.
 */
u16 MenuButtonTablePlace(void)
{
    u8 button = rd8(menu_button);
    u8 entry = (u8)(button << 3);
    bool carry = false;

    wr8(menu_scratch, button);
    for (int more = 0; more < SCREENS - 8; more++) {
        entry = add8(entry, rd8(menu_scratch), &carry);
    }
    entry = add8(entry, rd8(menu_screen), &carry);
    return (u16)(entry << 1);
}

/*
 * @routine C0:3296 MenuButtonNothing
 * WHAT IT DOES: The table entry for a button that does nothing on a screen.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuButtonNothing(void)
{
}
