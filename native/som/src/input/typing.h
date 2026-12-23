/* typing.h: text typed on a keyboard, the player's own or the one a phone shows, for the screen where a name is entered. */
#ifndef SOM_TYPING_H
#define SOM_TYPING_H

#include "system/types.h"

/* Once in each real update. `wanted`: a screen takes text now. What is typed while none does is forgotten. */
void typing_update(bool wanted);
bool typing_now(void);                  /* the keys are letters, and none but the arrows is a button */
bool typing_next(char *key);            /* 'A' to 'Z', '0' to '9', a space, or one of these */
enum { TYPED_ERASE = 8, TYPED_DONE = 13 };

/* The keyboard of a phone or tablet that has no other; elsewhere nothing happens. */
void typing_show_keyboard(bool shown);

#endif
