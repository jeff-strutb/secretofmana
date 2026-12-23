/* full_screens.c: see full_screens.h. */
#include "plus/full_screens.h"

#include "input/controls.h"
#include "menu/menu_buttons.h"
#include "menu/menu_screens.h"
#include "menu/status_screen.h"
#include "menu/text_choice.h"
#include "plus/plus.h"
#include "system/state.h"

static bool on_skills(void) { return g.menu_screen == MENU_SCREEN_WEAPON_SKILL || g.menu_screen == MENU_SCREEN_MAGIC_SKILL; }

static bool is_new(u16 button) { return button & g.pads_held[g.menu_pad] & (u16)~g.menu_pads_held_before[g.menu_pad]; }

static void open_weapons(void)
{
    g.menu_next_screen = MENU_SCREEN_WEAPON_SKILL;
    g.menu_grid_lit = false;
    MenuSoundConfirm();
    g.menu_leave = true;
}

/* From the magic it goes to the weapons, which all three have. */
void plus_menu_member(int member)
{
    if (!on_skills()) {
        MenuStatusOf(member);
        return;
    }
    g.menu_character = (u8)member;
    open_weapons();
}

/* On both sides the cursors begin anew. */
void plus_menu_other_screen(void)
{
    g.weapon_skill_cursor = g.magic_skill_cursor = 0;
    g.menu_choice = 0;
    g.menu_skills_started = false;
    g.menu_grid_lit = false;
    if (on_skills())
        MenuStatusOf(g.menu_character);
    else
        open_weapons();
}

static void go_to_next_member(void)
{
    for (int on = 1; on < HEROES; on++) {
        const int member = (g.menu_character + on) % HEROES;

        if (MenuIsMemberThere(member)) {
            plus_menu_member(member);
            return;
        }
    }
}

bool plus_menu_button(u16 button)
{
    if (!plus(PLUS_NEW_FULLSCREEN_MENU_CONTROLS) || !(on_skills() || g.menu_screen == MENU_SCREEN_STATUS))
        return false;
    switch (button) {
    case BUTTON_X:
        if (is_new(BUTTON_X))
            go_to_next_member();
        return true;
    case BUTTON_START:
        if (is_new(BUTTON_START))
            plus_menu_other_screen();
        return true;
    case BUTTON_B:
        return !on_skills();            /* there it tells more */
    default:
        return false;
    }
}
