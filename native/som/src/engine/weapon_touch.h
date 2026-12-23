/* weapon_touch.h: what a weapon touches. */
#ifndef SOM_WEAPON_TOUCH_H
#define SOM_WEAPON_TOUCH_H

#include "system/state.h"

void ObjectAskSound(Actor *a, u8 sound);        /* a sound heard from where the object stands; one from $80 on that waits is not replaced */

bool ObjectRecovers(const Actor *a);            /* "New Game +": a hero whom nothing strikes now */

/* The field of the map that the hero's weapon reaches: it changes, or it has an event. Hands back the number of that event for a hero
   whom a player leads, else NO_FIELD_EVENT. The event has no object, and none is started when the frame has one already. */
enum { NO_FIELD_EVENT = -1 };
int MapStrikeField(Actor *hero);

/* Whether two boxes do not touch. apart_x and apart_y are the low bytes of the distances of the two objects; turned_x and turned_y say that
   the one with the weapon is on the side of the smaller numbers. */
bool ObjectBoxesApart(Box met, Box weapon, u8 apart_x, u8 apart_y, bool turned_x, bool turned_y);

#endif
