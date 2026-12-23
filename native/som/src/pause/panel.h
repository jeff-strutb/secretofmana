/*
 * panel.h: how the pause menu looks: windows like the game's own over its picture. At the top the title and a window for each player, below
 * them the twelve controls in two columns, then the menu's own buttons in two rows, or while a control waits for its key, what to do. Without
 * a control among what is there: only the title over the buttons, in the middle. The button that lets others into the game stands in the place of
 * the third player's window, or where he has one in the title's; without controls in the first row.
 */
#ifndef SOM_PAUSE_PANEL_H
#define SOM_PAUSE_PANEL_H

#include "input/bindings.h"
#include "pause/canvas.h"

enum { CONTROLS_A_COLUMN = BUTTONS / 2 };

/* What can be chosen. The first are the controls: the left column downwards, then the right one. */
enum {
    ITEM_RESUME = BUTTONS, ITEM_QUICK_SAVE, ITEM_QUICK_LOAD, ITEM_DEFAULTS, ITEM_FULL_SCREEN, ITEM_WATCH, ITEM_LEAVE, ITEM_TITLE,
    ITEM_QUIT, ITEM_HOST, ITEM_PLAYER_1, ITEM_PLAYER_2, ITEM_PLAYER_3, ITEMS
};

/* The BUTTON_ bit whose work in the game the row tells, and what it does. */
u16 control_button(int item);
const char *control_name(int item);

enum { PROMPT_LINES = 2 };

/* All that the picture depends on. */
typedef struct PanelLook {
    u32 items_there;                    /* a bit for each */
    int player;                         /* whose controls are shown */
    int chosen;
    int awaiting;                       /* the control that waits for its key or button, or -1 */
    int asked_again;                    /* what wants to be chosen a second time, or -1: a way out, or the end of hosting */
    bool full_screen;
    bool hosting;
    bool guests;                        /* somebody is there who would be put out */
    int opening;                        /* updates since it opened, up to PANEL_OPEN */
    char bound_to[BUTTONS][24];
    char prompt[PROMPT_LINES][96];      /* while a control waits */
} PanelLook;

enum { PANEL_OPEN = 7 };                /* the windows have grown to their size, and what is in them is shown */

void panel_draw(Canvas *c, const PanelLook *look);

/* A row of buttons is centred, so where one stands depends on which are there. */
int item_at(int x, int y, u32 items_there);             /* -1: none */
/* Where a direction, one BUTTON_ bit, leads from an item. */
int item_beside(int item, u16 direction, u32 items_there, int player);

#endif
