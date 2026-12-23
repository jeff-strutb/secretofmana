/*
 * panel.h: how the pause menu looks: one window like the game's own over its picture, and in it lists in two columns, each with a name: the game,
 * leaving it, settings, playing together. What a setting is now stands at the right of its line. The lists are the same everywhere; what is not
 * there leaves no gap. The controls have a page of their own: a line with the players when there are several, the twelve controls in two columns,
 * and below the window two buttons, or while a control waits for its key, what to do.
 */
#ifndef SOM_PAUSE_PANEL_H
#define SOM_PAUSE_PANEL_H

#include "input/bindings.h"
#include "pause/canvas.h"

enum { CONTROLS_A_COLUMN = BUTTONS / 2 };

/* What can be chosen. The first are the controls: the left column downwards, then the right one. They are there on their own page alone. */
enum {
    ITEM_RESUME = BUTTONS, ITEM_QUICK_SAVE, ITEM_QUICK_LOAD, ITEM_LEAVE, ITEM_TITLE, ITEM_QUIT,
    ITEM_LANGUAGE, ITEM_FULL_SCREEN, ITEM_CONTROLS, ITEM_PLUS, ITEM_HOST, ITEM_WATCH,
    ITEM_DEFAULTS, ITEM_BACK, ITEM_PLAYER_1, ITEM_PLAYER_2, ITEM_PLAYER_3, ITEMS       /* the page of the controls, with those */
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
    bool in_japanese;
    int opening;                        /* updates since it opened, up to PANEL_OPEN */
    char bound_to[BUTTONS][24];
    char prompt[PROMPT_LINES][96];      /* while a control waits */
} PanelLook;

enum { PANEL_OPEN = 7 };                /* the window has grown to its size, and what is in it is shown */

void panel_draw(Canvas *c, const PanelLook *look);

/* Where one stands depends on which are there. */
int item_at(int x, int y, u32 items_there);             /* -1: none */
/* Where a direction, one BUTTON_ bit, leads from an item. */
int item_beside(int item, u16 direction, u32 items_there, int player);

#endif
