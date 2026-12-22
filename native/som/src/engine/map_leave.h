/* map_leave.h: the ways out of a map (g.leave_way, g.leave_state), and the sound an object asks for. */
#ifndef SOM_ENGINE_MAP_LEAVE_H
#define SOM_ENGINE_MAP_LEAVE_H

#include "system/state.h"

void MapLeaveStart(void);                       /* a frame of the way out by g.leave_way: MapCheckLeaving calls it until only the fade is left */
void MapLeaveWalkEnds(void);                    /* the short walk is over when the led hero's count has run out */
void MapLeaveTakenBack(Actor *hero);            /* off the map and back to the place that was kept */
void MapLeaveForFlight(void);                   /* fades out; a flight that goes by itself follows */

/* A sound from where the object stands on the screen. It takes the place of one that waits; ObjectAskSound
   (weapon_touch.h) does not. The number has bit 7 set, as in the reference: it waits to be played. */
void ObjectAskSoundAtPlace(const Actor *a, u8 sound);
void ObjectAskSoundIfPlayer(const Actor *hero, u8 sound);      /* only for a hero whom a player leads */

#endif
