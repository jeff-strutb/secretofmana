/* menu_buttons.c: what the buttons do on each menu screen. */
#include "menu/menu_buttons.h"

#include "input/controls.h"
#include "menu/controller_edit.h"
#include "menu/menu_choice.h"
#include "menu/menu_screens.h"
#include "menu/menu_setup.h"
#include "menu/name_entry.h"
#include "menu/skill_screens.h"
#include "menu/start_screen.h"
#include "menu/text_choice.h"
#include "menu/window_edit.h"
#include "plus/full_screens.h"
#include "save/save.h"
#include "system/state.h"

enum { SKILL_COLUMNS = 2 };

static u16 held(void)
{
    return g.pads_held[g.menu_pad];
}

/* ---- the window's colours and patterns ---- */

/*
 * @routine C0:2BBA MenuColorMix
 * @routine C0:2BF7 MenuWindowEditPart
 * WHAT IT DOES: Makes one part of the colour weaker with left, stronger with right.
 * HOW: Only right marks the colour as changed: after making a part weaker, Select closes the screen at once.
 */
static void MenuColorMix(int part)
{
    if (held() & BUTTON_LEFT)
        MenuColorPartDown(part);
    if (held() & BUTTON_RIGHT) {
        MenuColorPartUp(part);
        g.menu_setup_changed = true;
    }
}

/*
 * @routine C0:2BEA MenuWindowEditA
 * WHAT IT DOES: A held: the first part of the colour is mixed.
 */
static void MenuWindowEditA(void)
{
    MenuColorMix(0);
}

/*
 * @routine C0:2BF4 MenuWindowEditY
 * WHAT IT DOES: Y held: the second part of the colour is mixed.
 */
static void MenuWindowEditY(void)
{
    MenuColorMix(1);
}

/*
 * @routine C0:2BEF MenuWindowEditX
 * WHAT IT DOES: X held: the third part of the colour is mixed.
 */
static void MenuWindowEditX(void)
{
    MenuColorMix(2);
}

/*
 * @routine C0:2BFB MenuWindowEditSet
 * WHAT IT DOES: B or Start on the window edit screen: closes it.
 */
static void MenuWindowEditSet(void)
{
    if (MenuPadSameAsBefore())
        return;
    MenuKeepSetups();
    g.menu_leave = true;
}

/*
 * @routine C0:2C0F MenuWindowEditCancel
 * WHAT IT DOES: Select on the window edit screen: takes the old pattern and colours back.
 * HOW: If a colour had been made stronger the screen stays open and shows the old ones, with a sound; otherwise it closes.
 */
static void MenuWindowEditCancel(void)
{
    if (MenuPadSameAsBefore())
        return;
    MenuRestoreWindowSettings();
    if (g.menu_setup_changed) {
        MenuSoundCancel();
        MenuRedrawWindowSample();
        g.menu_setup_changed = false;
    } else {
        g.menu_leave = true;
        MenuKeepSetups();
    }
}

/* A, X or Y is held: left and right mix a colour, and the pattern stays as it is. */
static bool mixing_color(void)
{
    return (held() & (BUTTON_A | BUTTON_X | BUTTON_Y)) != 0;
}

static void change_pattern(int by)
{
    if (mixing_color())
        return;
    g.window_skin = (g.window_skin + by) & 7;
    MenuRedrawWindowSample();
}

/* Each pattern has a background of its own. */
static void change_background(int by)
{
    u8 *background = &g.skin_backgrounds[g.window_skin];

    if (mixing_color())
        return;
    *background = (*background + by) & 7;
    MenuRedrawWindowSample();
}

/*
 * @routine C0:2C3C MenuWindowPatternNext
 * WHAT IT DOES: Up on the window edit screen: the next of the eight window patterns.
 */
static void MenuWindowPatternNext(void)
{
    change_pattern(1);
}

/*
 * @routine C0:2C59 MenuWindowPatternBack
 * WHAT IT DOES: Down on the window edit screen: the pattern before.
 */
static void MenuWindowPatternBack(void)
{
    change_pattern(-1);
}

/*
 * @routine C0:2C76 MenuWindowColorsBack
 * WHAT IT DOES: Left on the window edit screen: the pattern's background before.
 */
static void MenuWindowColorsBack(void)
{
    change_background(-1);
}

/*
 * @routine C0:2C9A MenuWindowColorsNext
 * WHAT IT DOES: Right on the window edit screen: the pattern's next background.
 */
static void MenuWindowColorsNext(void)
{
    change_background(1);
}

/* ---- the lists of files ---- */

/* The choices before and behind the one the cursor is on; the first and the last are neighbours. */
static int choice_before(int choice) { return choice == 0 ? g.menu_choice_count - 1 : choice - 1; }
static int choice_behind(int choice) { return choice + 1 == g.menu_choice_count ? 0 : choice + 1; }

/* A fresh press without B, Y, Select or Start, which rules out Select itself. */
static bool file_cursor_moves(void)
{
    return !MenuPadSameAsBefore() && !(held() & (BUTTON_B | BUTTON_Y | BUTTON_SELECT | BUTTON_START));
}

static void move_file_cursor(int (*next)(int choice))
{
    if (file_cursor_moves())
        MenuGoToChoice(next(g.menu_choice));
}

/* On the game select screen, whose choices stand two by two. */
static void move_start_cursor(bool other_row)
{
    int to;

    if (!file_cursor_moves())
        return;
    to = StartScreenBeside(g.menu_choice, other_row, save_any_good());
    if (to != g.menu_choice)
        MenuGoToChoice(to);
}

static void MenuStartCursorBeside(void) { move_start_cursor(false); }
static void MenuStartCursorOtherRow(void) { move_start_cursor(true); }

/*
 * @routine C0:2CBE MenuFileCursorUp
 * WHAT IT DOES: Up on the file screens: the cursor goes one choice up, from the first to the last.
 */
static void MenuFileCursorUp(void)
{
    move_file_cursor(choice_before);
}

/*
 * @routine C0:2CF3 MenuFileCursorDown
 * WHAT IT DOES: Down on the file screens: the cursor goes one choice down, from the last to the first.
 */
static void MenuFileCursorDown(void)
{
    move_file_cursor(choice_behind);
}

/*
 * @routine C0:2D27 MenuGameSelectTake
 * WHAT IT DOES: B or Start on the game select screen: takes the choice, new game, file or a game to join.
 * HOW: Acts once a press, of the first pad only.
 */
static void MenuGameSelectTake(void)
{
    if (((g.pads_held[0] ^ g.menu_pads_held_before[0]) & 0xFF00) == 0)
        return;
    if (g.menu_choice == START_JOIN) {
        StartScreenJoin();
        return;
    }
    MenuSoundConfirm();
    SaveStartNewGame();
}

/*
 * @routine C0:2E65 SaveFileTake
 * WHAT IT DOES: B or Start on the screen for saving: goes on to show the chosen file.
 */
static void SaveFileTake(void)
{
    if (MenuPadSameAsBefore())
        return;
    g.menu_next_screen = MENU_SCREEN_SAVE_CONFIRM;
    g.menu_leave = true;
    g.menu_charge_chosen = false;
    MenuSoundConfirm();
}

/*
 * @routine C0:2E7D SaveFileWrite
 * WHAT IT DOES: B or Start on the screen that shows the file: saves the game in it.
 * HOW: Waits until B has been let go since the last screen.
 */
static void SaveFileWrite(void)
{
    enum { SOUND_SAVED = 2 };

    if (g.menu_pads_held_before[g.menu_pad] & BUTTON_B)
        return;
    SaveWriteSlot(g.menu_choice);
    save_set_last_slot(g.menu_choice);
    g.menu_leave = true;
    g.menu_charge_chosen = false;
    MenuSound(SOUND_SAVED);
}

/* ---- the skills ---- */

/*
 * @routine C0:2D61 MenuSkillsSwitch
 * WHAT IT DOES: Leaves one skill screen for the other. Each one's cursor is kept and put back.
 */
static void MenuSkillsSwitch(int next, u8 *kept_here, u8 kept_there)
{
    g.menu_next_screen = (u8)next;
    *kept_here = g.menu_choice;
    g.menu_choice = kept_there;
    MenuSoundConfirm();
    g.menu_grid_lit = false;
    g.menu_leave = true;
}

/*
 * @routine C0:2D36 MenuSkillsToMagic
 * WHAT IT DOES: R on the weapon skill screen: goes over to the magic skills. The hero has none.
 */
static void MenuSkillsToMagic(void)
{
    if (g.menu_character != 0)
        MenuSkillsSwitch(MENU_SCREEN_MAGIC_SKILL, &g.weapon_skill_cursor, g.magic_skill_cursor);
}

/*
 * @routine C0:2D50 MenuSkillsToWeapons
 * WHAT IT DOES: L on the magic skill screen: goes over to the weapon skills.
 */
static void MenuSkillsToWeapons(void)
{
    MenuSkillsSwitch(MENU_SCREEN_WEAPON_SKILL, &g.magic_skill_cursor, g.weapon_skill_cursor);
}

/*
 * @routine C0:2D6F MenuSkillsTake
 * WHAT IT DOES: B or Start on a skill screen: the first press lights the grid's cursor, the ones after it show the chosen
 * skill's data.
 */
static void MenuSkillsTake(void)
{
    if (MenuPadSameAsBefore())
        return;
    if (g.menu_skills_started) {
        MenuSoundConfirm();
        MenuShowSkillData();
        return;
    }
    g.menu_skills_started = true;
    if (g.menu_grid_lit)
        return;
    MenuMarkChoiceQuietly();
    MenuSoundConfirm();
    g.menu_grid_lit = true;
}

void MenuSkillsShow(int place)
{
    g.menu_skills_started = true;
    g.menu_choice = (u8)place;
    MenuSoundConfirm();
    MenuShowSkillData();                /* draws the windows anew, with this one lit */
}

/* The grid has been lit, and this is a fresh press. */
static bool skill_cursor_moves(void)
{
    return g.menu_grid_lit && !MenuPadSameAsBefore();
}

/*
 * @routine C0:2DAD MenuSkillsUp
 * WHAT IT DOES: Up on a skill screen: the cursor goes one row up in the grid of two columns, from the top to the bottom of
 * the other column.
 */
static void MenuSkillsUp(void)
{
    if (!skill_cursor_moves())
        return;
    if (g.menu_choice < SKILL_COLUMNS)
        MenuGoToChoice(g.menu_choice_count - 1 - g.menu_choice);
    else
        MenuGoToChoice(g.menu_choice - SKILL_COLUMNS);
}

/*
 * @routine C0:2DE2 MenuSkillsDown
 * WHAT IT DOES: Down on a skill screen: the cursor goes one row down in the grid, from the bottom to the top of the other
 * column.
 */
static void MenuSkillsDown(void)
{
    enum { SKILL_PLACES = 8 };

    if (!skill_cursor_moves())
        return;
    if (g.menu_choice >= SKILL_PLACES - SKILL_COLUMNS)
        MenuGoToChoice(SKILL_PLACES - 1 - g.menu_choice);
    else
        MenuGoToChoice(g.menu_choice + SKILL_COLUMNS);
}

/*
 * @routine C0:2E14 MenuSkillsLeft
 * WHAT IT DOES: Left on a skill screen: the cursor goes to the place before, from the first to the last.
 */
static void MenuSkillsLeft(void)
{
    if (skill_cursor_moves())
        MenuGoToChoice(choice_before(g.menu_choice));
}

/*
 * @routine C0:2E3D MenuSkillsRight
 * WHAT IT DOES: Right on a skill screen: the cursor goes to the next place, from the last to the first.
 */
static void MenuSkillsRight(void)
{
    if (skill_cursor_moves())
        MenuGoToChoice(choice_behind(g.menu_choice));
}

/* ---- the table ---- */

typedef void (*ButtonWork)(void);
typedef struct ButtonRow {
    u16 button;
    ButtonWork work[MENU_SCREENS];      /* NULL: the button does nothing on the screen */
} ButtonRow;

/* on both screens of the skills */
#define ON_SKILLS(work) [MENU_SCREEN_MAGIC_SKILL] = work, [MENU_SCREEN_WEAPON_SKILL] = work
/* on both screens whose cursor goes up and down a list */
#define ON_LISTS(work) [MENU_SCREEN_SAVE_FILE] = work, [MENU_SCREEN_LOAD_FILE] = work

/* in the order in which they are looked at */
static const ButtonRow button_rows[] = {
    { BUTTON_A, {
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowEditA,
        [MENU_SCREEN_CONTROLLER_EDIT] = MenuControllerHoldA } },
    { BUTTON_X, {
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowEditX,
        [MENU_SCREEN_CONTROLLER_EDIT] = MenuControllerHoldX } },
    { BUTTON_L, {
        [MENU_SCREEN_CONTROLLER_EDIT] = MenuControllerShoulder,
        [MENU_SCREEN_MAGIC_SKILL] = MenuSkillsToWeapons } },
    { BUTTON_R, {
        [MENU_SCREEN_CONTROLLER_EDIT] = MenuControllerShoulder,
        [MENU_SCREEN_WEAPON_SKILL] = MenuSkillsToMagic } },
    { BUTTON_B, {
        [MENU_SCREEN_GAME_SELECT] = MenuGameSelectTake,
        [MENU_SCREEN_SAVE_FILE] = SaveFileTake,
        [MENU_SCREEN_LOAD_FILE] = SaveLoadFileTake,
        [MENU_SCREEN_NAME_ENTRY] = MenuNameAddLetter,
        [MENU_SCREEN_ACTION_GRID] = MenuActionGridTake,
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowEditSet,
        [MENU_SCREEN_CONTROLLER_EDIT] = MenuControllerHoldB,
        [MENU_SCREEN_STATUS] = MenuStatusNextMember,
        ON_SKILLS(MenuSkillsTake),
        [MENU_SCREEN_SAVE_CONFIRM] = SaveFileWrite } },
    { BUTTON_Y, {
        [MENU_SCREEN_SAVE_FILE] = MenuPlainLeave,
        [MENU_SCREEN_LOAD_FILE] = MenuLoadFileCancel,
        [MENU_SCREEN_NAME_ENTRY] = MenuNameY,
        [MENU_SCREEN_ACTION_GRID] = MenuActionGridCancel,
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowEditY,
        [MENU_SCREEN_CONTROLLER_EDIT] = MenuControllerHoldY,
        [MENU_SCREEN_STATUS] = MenuPlainLeave,
        ON_SKILLS(MenuSkillsLeave),
        [MENU_SCREEN_SAVE_CONFIRM] = SaveConfirmCancel } },
    { BUTTON_SELECT, {
        [MENU_SCREEN_SAVE_FILE] = MenuPlainLeave,
        [MENU_SCREEN_LOAD_FILE] = MenuLoadFileCancel,
        [MENU_SCREEN_NAME_ENTRY] = MenuNameSelect,
        [MENU_SCREEN_ACTION_GRID] = MenuActionGridCancel,
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowEditCancel,
        [MENU_SCREEN_CONTROLLER_EDIT] = MenuControllerCancel,
        [MENU_SCREEN_STATUS] = MenuPlainLeave,
        ON_SKILLS(MenuSkillsLeave),
        [MENU_SCREEN_SAVE_CONFIRM] = SaveConfirmCancel } },
    { BUTTON_START, {
        [MENU_SCREEN_GAME_SELECT] = MenuGameSelectTake,
        [MENU_SCREEN_SAVE_FILE] = SaveFileTake,
        [MENU_SCREEN_LOAD_FILE] = SaveLoadFileTake,
        [MENU_SCREEN_NAME_ENTRY] = MenuNameDone,
        [MENU_SCREEN_ACTION_GRID] = MenuActionGridTake,
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowEditSet,
        [MENU_SCREEN_CONTROLLER_EDIT] = MenuControllerSet,
        [MENU_SCREEN_STATUS] = MenuStatusNextMember,
        ON_SKILLS(MenuSkillsTake),
        [MENU_SCREEN_SAVE_CONFIRM] = SaveFileWrite } },
    { BUTTON_UP, {
        [MENU_SCREEN_GAME_SELECT] = MenuStartCursorOtherRow,
        ON_LISTS(MenuFileCursorUp),
        [MENU_SCREEN_NAME_ENTRY] = MenuNameUp,
        [MENU_SCREEN_ACTION_GRID] = MenuActionGridUp,
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowPatternNext,
        ON_SKILLS(MenuSkillsUp) } },
    { BUTTON_DOWN, {
        [MENU_SCREEN_GAME_SELECT] = MenuStartCursorOtherRow,
        ON_LISTS(MenuFileCursorDown),
        [MENU_SCREEN_NAME_ENTRY] = MenuNameDown,
        [MENU_SCREEN_ACTION_GRID] = MenuActionGridDown,
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowPatternBack,
        ON_SKILLS(MenuSkillsDown) } },
    { BUTTON_LEFT, {
        [MENU_SCREEN_GAME_SELECT] = MenuStartCursorBeside,
        [MENU_SCREEN_NAME_ENTRY] = MenuNameLeft,
        [MENU_SCREEN_ACTION_GRID] = MenuActionGridLeft,
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowColorsBack,
        ON_SKILLS(MenuSkillsLeft) } },
    { BUTTON_RIGHT, {
        [MENU_SCREEN_GAME_SELECT] = MenuStartCursorBeside,
        [MENU_SCREEN_NAME_ENTRY] = MenuNameRight,
        [MENU_SCREEN_ACTION_GRID] = MenuActionGridRight,
        [MENU_SCREEN_WINDOW_EDIT] = MenuWindowColorsNext,
        ON_SKILLS(MenuSkillsRight) } }
};

/*
 * @routine C0:2BA5 MenuNoButton
 * WHAT IT DOES: What a screen does while no button is held.
 */
static void MenuNoButton(void)
{
    if (g.menu_screen == MENU_SCREEN_NAME_ENTRY)
        MenuNameNoButton();
    else if (g.menu_screen == MENU_SCREEN_CONTROLLER_EDIT)
        MenuControllerRelease();
}

/*
 * @routine C0:2B06 MenuButtons
 * @routine C0:2B9A MenuButtonDo
 * @routine C0:3275 MenuButtonTablePlace
 * WHAT IT DOES: Goes through the twelve buttons of the pad and does what each held one is for on this screen, then keeps
 * the pads to compare with next time.
 */
void MenuButtons(MenuLook look)
{
    enum { DIRECTIONS = BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN };
    u16 before = g.menu_pads_held_before[g.menu_pad];
    u16 at_work = look == MENU_ALL_BUTTONS ? held() : held() & (u16)~(before & DIRECTIONS);

    if (at_work & (u16)~before & DIRECTIONS)
        g.menu_pad_wait = 0;            /* a new direction repeats from here on */
    for (int i = 0; i < COUNT(button_rows); i++) {
        ButtonWork work = button_rows[i].work[g.menu_screen];

        if (at_work & button_rows[i].button && !plus_menu_button(button_rows[i].button) && work != NULL)
            work();
    }
    if (held() == 0)
        MenuNoButton();
    for (int player = 0; player < PLAYERS; player++)
        g.menu_pads_held_before[player] = g.pads_held[player];
}
