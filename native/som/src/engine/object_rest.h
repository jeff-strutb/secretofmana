/* object_rest.h: what has befallen an object since its last turn, and bringing it to rest. */
#ifndef SOM_ENGINE_OBJECT_REST_H
#define SOM_ENGINE_OBJECT_REST_H

#include "system/state.h"

/* Asks the fighting rules what has befallen it and shows that: a number, an animation, new conditions, the hit points.
   `by_event` when an event of the story does it to him. */
void ObjectTurnBefell(Actor *a, bool by_event);
/* The same in the object's own turn, but not while the fight stands still nor for the one an event has in hand. Hands back
   what nobody_on_screen of ScriptCall (sprite/script_run.h) is after it. */
bool ObjectTurnRules(Actor *a);

/* One frame of the effect an object is under: a number over its head swings and goes; shots and landed spells move. */
void ObjectEffectMove(Actor *a);

void ObjectBringToRest(Actor *a);               /* attack, charge, moving colours, speed and forced frame end */
void ObjectDropAttack(Actor *a);                /* a charged blow under way ends, and the weapon recharges */
void ObjectColoursRest(Actor *a);               /* moving colours stop, and the plain ones come back */

/* A boss lets go of the hero he holds; for the end of EnemyHolder. */
void EnemyHolderRelease(Actor *boss);

#endif
