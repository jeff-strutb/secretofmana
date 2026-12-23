/* name_entry.h: the screen where a character gets a name. */
#ifndef SOM_NAME_ENTRY_H
#define SOM_NAME_ENTRY_H

#include "system/types.h"

void NameEntryOpen(void);                       /* opens screen 3 for the character g.menu_member */

/* Puts the four corners of a frame round a letter's place, as the first four of g.menu_sprites, which are to be shown.
   The action grid's screen uses it for the charge. */
void NameEntryPlaceFrame(int x, int y);

bool MenuNameFrameTo(int x, int y);             /* round the letter nearest to a place on the screen; false: none is near */
bool MenuNameIsAt(int x, int y);                /* on the window with the name, or close to it */

/* In every frame of the screen: what was typed goes into the name; a space stands for the letter in the frame. */
void MenuNameObeyTyping(void);

/* What the buttons do on the screen, for the table of the buttons. */
void MenuNameAddLetter(void);                   /* B */
void MenuNameY(void);                           /* Y: takes the last letter away */
void MenuNameSelect(void);                      /* Select: the same */
void MenuNameDone(void);                        /* Start */
void MenuNameLeft(void);
void MenuNameRight(void);
#if JP
void MenuNameUp(void);                          /* the American screen has nothing for up and down */
void MenuNameDown(void);
#endif
void MenuNameNoButton(void);                    /* no button held */

#endif
