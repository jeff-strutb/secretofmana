/*
 * blocking.h: "New Game +": a hero holds his weapon against blows while his player holds the R button. A blow from the front or the side
 * does nothing then, and who comes too near to a glove is thrown.
 */
#ifndef SOM_BLOCKING_H
#define SOM_BLOCKING_H

#include "system/state.h"

void plus_blocking_step(void);                          /* each frame, before the buttons do anything else */
bool plus_can_block(const Actor *hero);                 /* if he is asked to now, or he does already */
bool plus_blocks_blow(Actor *struck, Actor *attacker);  /* this one does nothing: he has turned it away */
bool plus_blocking(const Actor *hero);                  /* he is seen holding it */

#endif
