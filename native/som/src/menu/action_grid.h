/*
 * action_grid.h: how an ally fights by himself: a square of a grid of 4 by 4, and the charge to go for.
 */
#ifndef SOM_ACTION_GRID_H
#define SOM_ACTION_GRID_H

void MenuSetupActionGrid(void);         /* opens the screen for g.menu_character */
void MenuPlaceChargeCursor(void);       /* the frame round the charge, g.menu_choice */
void MenuStoreActionGrid(void);         /* the hero fights by the square and charge chosen; his script starts anew */
void MenuShowGridHelp(void);            /* the line of help for the square */
void MenuShowChargeHelp(void);          /* and the one for the charge */

#endif
