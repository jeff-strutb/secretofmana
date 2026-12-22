/* menu_loop.c: the menus that take the whole screen: the loop they all run in. */
#include "menu/menu_loop.h"

#include "data/data.h"
#include "engine/pads.h"
#include "menu/action_grid.h"
#include "menu/controller_edit.h"
#include "menu/menu_buttons.h"
#include "menu/menu_screens.h"
#include "menu/menu_setup.h"
#include "menu/menu_sprites.h"
#include "menu/menu_transfer.h"
#include "menu/name_entry.h"
#include "menu/save_screen.h"
#include "menu/skill_screens.h"
#include "menu/status_screen.h"
#include "menu/text.h"
#include "menu/window_edit.h"
#include "system/frame.h"
#include "system/state.h"
#include "video/video.h"

/* What sets each screen up, by MenuScreenNumber. */
static void (*const open_screen[MENU_SCREENS])(void) = {
    [MENU_SCREEN_GAME_SELECT] = SaveOpenStartList,
    [MENU_SCREEN_SAVE_FILE] = SaveOpenListInGame,
    [MENU_SCREEN_LOAD_FILE] = SaveOpenListAtStart,
    [MENU_SCREEN_NAME_ENTRY] = NameEntryOpen,
    [MENU_SCREEN_ACTION_GRID] = MenuSetupActionGrid,
    [MENU_SCREEN_WINDOW_EDIT] = MenuSetupWindowEdit,
    [MENU_SCREEN_CONTROLLER_EDIT] = MenuSetupController,
    [MENU_SCREEN_STATUS] = MenuSetupStatus,
    [MENU_SCREEN_MAGIC_SKILL] = MenuSetupMagicSkills,
    [MENU_SCREEN_WEAPON_SKILL] = MenuSetupWeaponSkills,
    [MENU_SCREEN_SAVE_CONFIRM] = SaveOpenSlot
};

/*
 * @routine C0:1E94 MenuSendChanges
 * WHAT IT DOES: Shows what the menu has changed: the map, or the sprites and the one colour that blinks.
 */
static void MenuSendChanges(void)
{
    enum { BLINKING_COLOUR = 30 };

    if (g.menu_map_changed)
        MenuSendTileMap();
    if (g.menu_sprites_changed) {
        MenuSendSprites();
        video_colours(BLINKING_COLOUR, 1, &g.menu_blink_colour);
    }
    g.menu_map_changed = false;
    g.menu_sprites_changed = false;
}

/* One frame of an open screen; the pads are looked at in every fourth. False when the game goes elsewhere. */
static bool run_screen(void)
{
    enum { FRAMES_A_LOOK = 4 };

    MenuSendChanges();
    MenuIdleCount();
    MenuCursorBlink();
    g.menu_pad_wait++;
    if (g.menu_pad_wait == FRAMES_A_LOOK) {
        g.menu_pad_wait = 0;
        ScreenReadPads();
        if (flow_leaving())
            return false;
        MenuButtons();
    }
    return !flow_leaving();
}

/* The last screen is dark: nothing of the menu is left for the text and the map. */
static void clean_up(int character)
{
    if (g.menu_screen != MENU_SCREEN_SAVE_CONFIRM && g.menu_screen != MENU_SCREEN_NAME_ENTRY)
        MenuSound(1);
    MenuClearBuffers();
    MenuSendTileMap();
    TextLeaveMenu();
    g.text_mode = TEXT_ON_MAP;
    g.text_status = (TextStatus){ 0 };
    g.menu_character = (u8)character;
}

/*
 * @routine C0:1D97 MenuRun
 * WHAT IT DOES: Runs a menu that takes the whole screen, from the picture it replaces to the end: names, saving, status,
 * settings.
 * HOW: The door gives the first screen. A screen leaves with the number of the next one, or MENU_SCREEN_NONE. The
 * background drifts in every frame in which a screen can be seen, while it is faded too.
 */
Progress MenuRun(MenuDoor door, int member)
{
    enum { BEGIN, LEAVE_PICTURE, LEAVE_SCREEN, SHOW, RUN, LEAVE_MENU };
    static Step step;
    static MenuDoor opened_by;
    static int named, character;
    static u8 screen;
    static bool drifts;
    static FrameEnd frame_end;

    if (step_at(&step) == BEGIN) {
        opened_by = door;
        named = member;
        character = g.menu_character;
        drifts = false;
        frame_end = frame_end_set(FRAME_END_NONE);
        step_to(&step, LEAVE_PICTURE);
    }
    if (drifts)
        MenuBackgroundDrift();

    for (;;) {
        switch (step_at(&step)) {
        case LEAVE_PICTURE:
            if (MenuFadeOut() == WAITING)
                return WAITING;
            MenuFindMember();
            TextResetSteps();
            MenuStart(opened_by);
            screen = data.menu_first_screens[opened_by];
            step_to(&step, LEAVE_SCREEN);
            break;

        case LEAVE_SCREEN:
            if (MenuFadeOut() == WAITING)
                return WAITING;
            g.menu_screen = screen;
            g.menu_member = (u8)named;
            named = BOY;                /* a new game goes from the choice of games to the boy's name */
            g.menu_dark = false;
            drifts = false;
            MenuBeginScreen();
            open_screen[screen]();
            drifts = true;
            step_to(&step, SHOW);
            break;

        case SHOW:
            if (MenuFadeIn() == WAITING)
                return WAITING;
            step_to(&step, RUN);
            return WAITING;

        case RUN:
            if (!run_screen() || !g.menu_leave)
                return WAITING;
            screen = g.menu_next_screen;
            step_to(&step, screen == MENU_SCREEN_NONE ? LEAVE_MENU : LEAVE_SCREEN);
            break;

        case LEAVE_MENU:
            if (MenuFadeOut() == WAITING)
                return WAITING;
            clean_up(character);
            frame_end_set(frame_end);
            return step_end(&step);
        }
    }
}
