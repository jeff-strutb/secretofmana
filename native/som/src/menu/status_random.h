/*
 * status_random.h: the random numbers of the fighting rules, a generator of their own.
 */
#ifndef SOM_STATUS_RANDOM_H
#define SOM_STATUS_RANDOM_H

#include "system/types.h"

u8 StatusRandom(void);                  /* 0 to 255 */
u8 StatusRandomBelow(u8 limit);         /* 0 to limit - 1; 0 for a limit of 0. Draws one number */
void StatusVariablesClear(u16 seed);    /* a map starts: clears the rules' variables and the messages that wait, and
                                           starts the numbers from the seed; 0 stands for one of its own.
                                           The messages are cleared by TextQueueStartMap() */

#endif
