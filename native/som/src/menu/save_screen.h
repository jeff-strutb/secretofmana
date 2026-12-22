/* save_screen.h: the screens that list the save slots and show what is in one. */
#ifndef SOM_SAVE_SCREEN_H
#define SOM_SAVE_SCREEN_H

/* The openings of screens 0, 1, 2 and 10, for the table of the screens. */
void SaveOpenStartList(void);                   /* a new game or a saved one */
void SaveOpenListInGame(void);                  /* the slots, to save in one */
void SaveOpenListAtStart(void);                 /* the slots, to go on from one */
void SaveOpenSlot(void);                        /* what is in the slot chosen, g.menu_choice */

void SaveDrawList(void);                        /* draws the texts of all four slots of the list; from MenuDrawScreen */

/* The player whose controller the menu listens to, g.menu_player and g.menu_pad: the one who started
   the event that opened it, else the first. */
void MenuFindLeadingPlayer(void);

#endif
