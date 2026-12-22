/* setup_actor.h: what the setup scripts do in one go (setup_script.c). */
#ifndef SOM_ACTOR_SETUP_ACTOR_H
#define SOM_ACTOR_SETUP_ACTOR_H

#include "system/state.h"

void ActorPlaceFromMap(Actor *a);               /* g.setup_enemy at g.setup_enemy_place, with its values and colours */
void ActorSetupBlankLayer(void);                /* the layer a big enemy is drawn on, here and on the screen */
void ActorSetupClearTurnLayer(void);            /* the turning layer the same way */
void ActorSetupClearRecords(void);              /* the helpers' records, all lists of sprites, and what the actors share */

#endif
