/*
 * menu_screens.h: the menus that take the whole screen: their numbers. What each is made of: data.menu_screens.
 */
#ifndef SOM_MENU_SCREENS_H
#define SOM_MENU_SCREENS_H

typedef enum MenuScreenNumber {       /* g.menu_screen, g.menu_next_screen */
    MENU_SCREEN_GAME_SELECT, MENU_SCREEN_SAVE_FILE, MENU_SCREEN_LOAD_FILE, MENU_SCREEN_NAME_ENTRY,
    MENU_SCREEN_ACTION_GRID, MENU_SCREEN_WINDOW_EDIT, MENU_SCREEN_CONTROLLER_EDIT, MENU_SCREEN_STATUS,
    MENU_SCREEN_MAGIC_SKILL, MENU_SCREEN_WEAPON_SKILL, MENU_SCREEN_SAVE_CONFIRM, MENU_SCREENS,
    MENU_SCREEN_NONE = 0xFF     /* the menu closes */
} MenuScreenNumber;

#endif
