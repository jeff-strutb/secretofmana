/*
 * actor_points.h: what has been done to an actor's hit points and magic points since its last turn.
 */
#ifndef SOM_ACTOR_POINTS_H
#define SOM_ACTOR_POINTS_H

#include "system/state.h"

/* Works damage, healing, magic_loss and magic_gain into the points, with the act, the number and the sound for it. */
void StatusPointsSettle(Actor *who);

enum { SOUND_WALL = 0x2F };             /* of a blow on a wall */
void StatusSoundOfBlow(const Actor *who, u8 sound);     /* from the side where he stands */

#endif
