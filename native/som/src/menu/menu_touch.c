/* menu_touch.c: see menu_touch.h. What is on a screen is touched itself; how to leave it is on the controls beside it (input/touch.h). */
#include "menu/menu_touch.h"

#include <stdlib.h>

#include "input/controls.h"
#include "input/told.h"
#include "input/typing.h"
#include "menu/controller_edit.h"
#include "menu/menu_buttons.h"
#include "menu/menu_choice.h"
#include "menu/menu_screens.h"
#include "menu/name_entry.h"
#include "menu/start_screen.h"
#include "menu/status_screen.h"
#include "menu/text_choice.h"
#include "menu/window_edit.h"
#include "plus/full_screens.h"
#include "plus/plus.h"
#include "save/save.h"
#include "system/state.h"
#include "system/language.h"

enum { CELL = 8, MAP_COLUMNS = 32 };

static void press(u16 buttons) { g.pads_held[g.menu_pad] |= buttons; }

/* The window of a choice at a place; -1: none. */
static int window_at(int x, int y)
{
    const int column = x / CELL, row = y / CELL;

    for (int i = 0; i < g.menu_choice_count; i++) {
        const int left = g.choice_windows[i].cell % MAP_COLUMNS, top = g.choice_windows[i].cell / MAP_COLUMNS;

        if (x >= 0 && y >= 0 && column >= left && column < left + g.choice_windows[i].columns + 2 && row >= top
            && row < top + g.choice_windows[i].rows + 2)
            return i;
    }
    return -1;
}

static bool window_tapped(int *window)
{
    int x, y;

    *window = told_tap(g.menu_pad, &x, &y) ? window_at(x, y) : -1;
    return *window >= 0;
}

/* A finger was lifted after a stroke to the side: 1 to the left, which brings what lies to the right, -1 to the right. */
static int stroke_aside(void)
{
    enum { FAR = 32 };
    const TouchFinger f = told_finger(g.menu_pad);
    TouchFinger lifted;
    const int left = f.from_x - f.x;

    if (f.held || !f.moved || !told_lift(g.menu_pad, &lifted) || abs(left) < FAR || abs(left) < abs(f.y - f.from_y))
        return 0;
    return left > 0 ? 1 : -1;
}

/* ---- the files ---- */

static void obey_on_files(void)
{
    int window;

    if (told_piece(g.menu_pad, TOUCH_BACK))
        press(BUTTON_Y);
    if (!window_tapped(&window))
        return;
    if (g.menu_screen == MENU_SCREEN_GAME_SELECT && window == START_FILE && !save_any_good())
        return;                         /* no file has been saved */
    if (window != g.menu_choice)
        MenuGoToChoice(window);
    press(BUTTON_B);
}

static void obey_on_file(void)
{
    if (told_piece(g.menu_pad, TOUCH_BACK))
        press(BUTTON_Y);
    else if (told_piece(g.menu_pad, TOUCH_DONE))
        press(BUTTON_B);
}

/* ---- a name ---- */

/* On the machine of the player who enters it. */
static void show_keyboard(bool shown)
{
    if (g.menu_pad == player_here())
        typing_show_keyboard(shown);
}

/* The frame goes with the finger, and the letter it is on when the finger is lifted is taken. */
static void obey_on_name(void)
{
    const TouchFinger f = told_finger(g.menu_pad);
    TouchFinger lifted;

    if (told_piece(g.menu_pad, TOUCH_ERASE))
        press(BUTTON_Y);
    else if (told_piece(g.menu_pad, TOUCH_DONE))
        press(BUTTON_START);
    else if (f.held)
        (void)MenuNameFrameTo(f.x, f.y);
    else if (!told_lift(g.menu_pad, &lifted))
        return;
    else if (MenuNameIsAt(lifted.x, lifted.y))
        show_keyboard(true);
    else if (MenuNameFrameTo(lifted.x, lifted.y))
        press(BUTTON_B);
    else
        show_keyboard(false);           /* it hides the table */
}

/* ---- the settings ---- */

static void tap_grid(int x, int y)
{
    const int LEFT = japanese ? 32 : 40, TOP = 56, SQUARE = 32, SQUARES = 4,
        CHARGES_LEFT = japanese ? 184 : 208, FIRST_CHARGE = 48, CHARGE = 16;
    const int column = (x - LEFT) / SQUARE, row = (y - TOP) / SQUARE, charge = (y - FIRST_CHARGE) / CHARGE;

    if (x >= CHARGES_LEFT && y >= FIRST_CHARGE && charge < g.menu_choice_count) {
        MenuChargeGoTo(charge);
        MenuSoundCursor();
        if (!g.menu_charge_chosen)
            press(BUTTON_B);
    } else if (x >= LEFT && column < SQUARES && y >= TOP && row < SQUARES) {
        if (g.menu_charge_chosen)
            MenuActionGridCancel();
        MenuGridGoTo(row * SQUARES + column);
        MenuSoundCursor();
    }
}

static void obey_on_grid(void)
{
    int x, y;

    if (told_piece(g.menu_pad, TOUCH_BACK)) {
        g.menu_charge_chosen = false;   /* off the screen from either part */
        press(BUTTON_Y);
    } else if (told_piece(g.menu_pad, TOUCH_DONE)) {
        g.menu_charge_chosen = true;    /* both count as they stand */
        press(BUTTON_B);
    } else if (told_tap(g.menu_pad, &x, &y)) {
        tap_grid(x, y);
    }
}

/* Along the longer way of a stroke. */
static u16 direction(int right, int down)
{
    if (abs(right) > abs(down))
        return right > 0 ? BUTTON_RIGHT : BUTTON_LEFT;
    return down > 0 ? BUTTON_DOWN : BUTTON_UP;
}

/* The three gauges follow the finger that landed on them. */
static bool slide_gauge(const TouchFinger *f)
{
    enum { LEFT = 0xAB, WIDE = 64, AROUND = 10, FIRST_LINE = 0x24, LINES_APART = 16, DOTS_A_STEP = 2, MOST = 31 };
    const int part = (f->from_y - FIRST_LINE + LINES_APART / 2) / LINES_APART, at = (f->x - LEFT) / DOTS_A_STEP;

    if (f->from_x < LEFT - AROUND || f->from_x > LEFT + WIDE + AROUND || f->from_y < FIRST_LINE - LINES_APART / 2 || part > 2)
        return false;
    if (f->held)
        MenuColorPartSet(part, at < 0 ? 0 : at > MOST ? MOST : at);
    return true;
}

/* A stroke over the sample: to the side for its background, up or down for its frame; a tap brings the next background. */
static void obey_on_window(void)
{
    enum { SAMPLE_RIGHT = 132, SAMPLE_BOTTOM = 84, SAMPLE_TOP = 40 };
    const TouchFinger f = told_finger(g.menu_pad);
    const bool on_gauge = slide_gauge(&f);
    TouchFinger lifted;

    if (told_piece(g.menu_pad, TOUCH_BACK)) {
        MenuRestoreWindowSettings();
        MenuKeepSetups();
        g.menu_leave = true;
    } else if (told_piece(g.menu_pad, TOUCH_DONE)) {
        press(BUTTON_B);
    } else if (told_lift(g.menu_pad, &lifted) && !on_gauge) {
        if (f.from_x < SAMPLE_RIGHT && f.from_y >= SAMPLE_TOP && f.from_y < SAMPLE_BOTTOM)
            press(f.moved ? direction(f.x - f.from_x, f.y - f.from_y) : BUTTON_RIGHT);
    }
}

/* A button's window gives it the next thing to do; the picture of the controller exchanges its shoulders. */
static void obey_on_controller(void)
{
    enum { PICTURE_LEFT = 164, PICTURE_RIGHT = 212, PICTURE_BOTTOM = 30 };
    int x, y;

    if (told_piece(g.menu_pad, TOUCH_BACK)) {
        MenuControllerLeaveAsBefore();
    } else if (told_piece(g.menu_pad, TOUCH_DONE)) {
        press(BUTTON_START);
    } else if (told_tap(g.menu_pad, &x, &y)) {
        const int window = window_at(x, y);

        if (window >= 0)
            MenuControllerTurn(window);
        else if (x >= PICTURE_LEFT && x < PICTURE_RIGHT && y < PICTURE_BOTTOM)
            MenuControllerCross();
    }
}

/* ---- a hero ---- */

/* Another whose portrait was touched; -1: none. */
static int other_hero_taken(void)
{
    for (int which = 0; which < 2; which++) {
        const int hero = told_piece(g.menu_pad, TOUCH_ALLY + which) ? touch_other_hero(g.menu_character, which) : -1;

        if (hero >= 0 && MenuIsMemberThere(hero))
            return hero;
    }
    return -1;
}

static void obey_on_status(void)
{
    const int hero = other_hero_taken();

    if (told_piece(g.menu_pad, TOUCH_BACK))
        press(BUTTON_Y);
    else if (hero >= 0)
        MenuStatusOf(hero);
    else if (told_piece(g.menu_pad, TOUCH_SWITCH))
        plus_menu_other_screen();
    else if (stroke_aside() != 0)
        press(plus(PLUS_NEW_FULLSCREEN_MENU_CONTROLS) ? BUTTON_X : BUTTON_B);
}

static void obey_on_skills(void)
{
    const bool other = told_piece(g.menu_pad, TOUCH_SWITCH) || stroke_aside() != 0;
    const int hero = other_hero_taken();
    int window;

    if (told_piece(g.menu_pad, TOUCH_BACK))
        press(BUTTON_Y);
    else if (hero >= 0)
        plus_menu_member(hero);
    else if (told_piece(g.menu_pad, TOUCH_STATUS))
        plus_menu_other_screen();
    else if (other)
        press(g.menu_screen == MENU_SCREEN_WEAPON_SKILL ? BUTTON_R : BUTTON_L);
    else if (window_tapped(&window))
        MenuSkillsShow(window);
}

void MenuObeyTouch(void)
{
    static void (*const obey_on[MENU_SCREENS])(void) = {
        [MENU_SCREEN_GAME_SELECT] = obey_on_files, [MENU_SCREEN_SAVE_FILE] = obey_on_files, [MENU_SCREEN_LOAD_FILE] = obey_on_files,
        [MENU_SCREEN_NAME_ENTRY] = obey_on_name, [MENU_SCREEN_ACTION_GRID] = obey_on_grid, [MENU_SCREEN_WINDOW_EDIT] = obey_on_window,
        [MENU_SCREEN_CONTROLLER_EDIT] = obey_on_controller, [MENU_SCREEN_STATUS] = obey_on_status,
        [MENU_SCREEN_MAGIC_SKILL] = obey_on_skills, [MENU_SCREEN_WEAPON_SKILL] = obey_on_skills, [MENU_SCREEN_SAVE_CONFIRM] = obey_on_file
    };

    obey_on[g.menu_screen]();
}
