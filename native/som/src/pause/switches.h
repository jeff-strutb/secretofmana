/*
 * switches.h: the page of the pause menu where a "New Game +" is set: its switches (plus/plus.h) and what each is now, eight at a time.
 * It stands in the menu's place, as the quick save's card does.
 */
#ifndef SOM_PAUSE_SWITCHES_H
#define SOM_PAUSE_SWITCHES_H

#include "pause/canvas.h"

/* What can be chosen: the switches of the page downwards, then the buttons below them. */
enum { SWITCHES_A_PAGE = 8, SWITCHES_BEFORE = SWITCHES_A_PAGE, SWITCHES_BACK, SWITCHES_NEXT, SWITCHES_ITEMS };

typedef struct SwitchesPlace { int page, chosen; } SwitchesPlace;

/* All that the picture depends on. */
typedef struct SwitchesLook {
    SwitchesPlace place;
    u32 on;                             /* a bit for each switch of the page */
} SwitchesLook;

SwitchesLook switches_look(SwitchesPlace place);
void switches_draw(Canvas *c, const SwitchesLook *look);

int switches_at(int x, int y, int page);        /* -1: nothing */
SwitchesPlace switches_beside(SwitchesPlace place, u16 direction);     /* one BUTTON_ bit; to the side of a switch lies the next page */
int switches_page_beside(int page, int by);
int switches_number(SwitchesPlace place);       /* in plus.h, of a place on a switch */

#endif
