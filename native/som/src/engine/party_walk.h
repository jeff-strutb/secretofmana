/* party_walk.h: the three heroes as a party: coming onto a map, following the one who leads, gathering. */
#ifndef SOM_ENGINE_PARTY_WALK_H
#define SOM_ENGINE_PARTY_WALK_H

#include "system/state.h"

/* Makes the heroes ready for the map that has just been loaded: place, plane, pictures, player, and their first steps. */
void PartyEnterMap(void);

void ObjectFollowLeader(void);          /* the speeds of those whom no player leads; one who is stuck gets a way round */
void ObjectGatherParty(void);           /* while g.party_gathering: whether they have come together, and who waits for whom */

/* ---- between the files of the walking ---- */
void ObjectFindDetour(Actor *a);        /* for one who could not get on six times: a step aside, a->stun frames long */

#endif
