/* object_life.h: what an object does by itself from frame to frame, and what a change of its condition does to it. */
#ifndef SOM_ENGINE_OBJECT_LIFE_H
#define SOM_ENGINE_OBJECT_LIFE_H

#include "sprite/script_run.h"
#include "system/state.h"

void ObjectUpdateOthers(void);                          /* counters of all but the heroes; those far off the screen sleep or go */
void ObjectSortDrawOrder(void);                         /* g.draw_list_0 and _1: who is in use, by how far down the screen */

/* Its script gives the next order, if it may act now, and the order is carried out. For a hero nobody_on_screen is made
   here. Hands back what nobody_on_screen is for the animation that follows. */
bool ObjectChooseDeed(Actor *a, ScriptCall call);
bool ObjectObeyScript(Actor *a, ScriptCall call);

/* What the fighting rules changed: CHANGED_ bits, and the ailments it has now. */
void ObjectConditionChanged(Actor *a, u8 changes, u16 ailments);
void ObjectClearAction(Actor *a);                       /* breaks off movement, animation, blow, spell and the script's order */

/* The heroes against all others: gaps, blows, events by nearness and touch, standing in the way, pushing. */
void ObjectMeetAll(void);

#endif
