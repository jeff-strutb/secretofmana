/*
 * menu_buttons.h: what each button does on each of the big menu screens.
 */
#ifndef SOM_MENU_BUTTONS_H
#define SOM_MENU_BUTTONS_H

#include "system/types.h"

void MenuButtons(void);                 /* does what each held button of g.menu_pad is for, then keeps the pads */
bool MenuPadSameAsBefore(void);         /* B, Y, Select, Start and the directions are as at the last look */
void MenuPlainLeave(void);              /* on a fresh press: leaves the screen */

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
