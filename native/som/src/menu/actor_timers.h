/*
 * actor_timers.h: what ends by itself: ailments, magic, a fall; and the controller setups while a hero is confused.
 */
#ifndef SOM_ACTOR_TIMERS_H
#define SOM_ACTOR_TIMERS_H

#include "system/state.h"

void StatusTimers(Actor *who);          /* a turn's worth of everything */
void StatusPlaceMark(void);             /* marks where the first active player's hero stands */
void StatusLeavePlaceMark(Actor *who);  /* once he has left it FLAG_AT_MARKED_PLACE is cleared */
void StatusPadsTurn(void);              /* the players' setups, turned round for a confused hero */

void StatusPlaceForget(void);           /* all marked places become 0, 0: TextQueueReset did it in the original by clearing
                                           512 bytes from the messages on */

#endif
