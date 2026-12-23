/*
 * menu_buttons.h: what each button does on each of the big menu screens.
 */
#ifndef SOM_MENU_BUTTONS_H
#define SOM_MENU_BUTTONS_H

#include "system/types.h"

typedef enum MenuLook {
    MENU_ALL_BUTTONS,           /* the look at which what is held repeats */
    MENU_NEW_DIRECTIONS         /* a look between two of those, for a new press: a direction held since before does not repeat */
} MenuLook;
void MenuButtons(MenuLook look);        /* does what each held button of g.menu_pad is for, then keeps the pads */
bool MenuPadSameAsBefore(void);         /* B, Y, Select, Start and the directions are as at the last look */
void MenuPlainLeave(void);              /* on a fresh press: leaves the screen */

/* ---- for a finger, menu_touch.c ---- */
void MenuSkillsShow(int place);         /* lights a place of the grid and shows the skill's data */
void MenuStatusOf(int member);          /* opens the status screen anew for him */
void MenuGridGoTo(int square);          /* the action grid's square, and its charge */
void MenuChargeGoTo(int charge);

/* ---- menu_screen_buttons.c: for the table of the buttons ---- */
void SaveConfirmCancel(void);           /* back to the list of files */
void SaveLoadFileTake(void);            /* goes on with the file chosen, or begins a new game when it is bad */
void MenuLoadFileCancel(void);          /* back to the choice of a new or a saved game */
void MenuStatusNextMember(void);
void MenuActionGridTake(void);          /* first the square, then the charge */
void MenuActionGridCancel(void);
void MenuActionGridUp(void);
void MenuActionGridDown(void);
void MenuActionGridLeft(void);
void MenuActionGridRight(void);
void MenuSkillsLeave(void);

#endif
