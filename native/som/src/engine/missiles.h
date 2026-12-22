/* missiles.h: weapons that are thrown or shot. Three for each object, in Actor.missiles. */
#ifndef SOM_MISSILES_H
#define SOM_MISSILES_H

#include "engine/object_draw.h"
#include "system/state.h"

enum { MISSILE_STRAIGHT = 1, MISSILE_LONG = 2, MISSILE_COMES_BACK = 3 };    /* kinds; from 3 on all come back */
enum { WAY_UP, WAY_DOWN, WAY_RIGHT, WAY_LEFT };                                /* Missile.way */

void ObjectShoot(Actor *a);                     /* sends out what its weapon shoots, more of it with a charge; nothing while some fly */
void WeaponMissilesStep(Actor *owner);          /* one frame of all three; with the last one the attack is over and he recharges */

/* ---- between the files of the drawing ---- */
void WeaponMissilesDraw(Actor *owner);
ScreenSpot WeaponMissileOnScreen(const Missile *m);

#endif
