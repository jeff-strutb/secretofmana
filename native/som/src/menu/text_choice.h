/* text_choice.h: choosing between the answers in a text, and the sounds of a choice, shared by the answers in a text and the big menus. */
#ifndef SOM_TEXT_CHOICE_H
#define SOM_TEXT_CHOICE_H

#include "system/types.h"

void MenuSoundConfirm(void);
void MenuSoundCursor(void);
void MenuSoundCancel(void);

/* A text waits for the player to choose an answer; `goes_back`: he may also leave without one. */
bool TextAwaitsAnswer(bool *goes_back);
int TextChooser(void);                  /* the player who is to choose; -1: no text waits for that */

#endif
