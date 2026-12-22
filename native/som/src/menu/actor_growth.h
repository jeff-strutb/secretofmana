/*
 * actor_growth.h: weapon skill points, experience and levels.
 */
#ifndef SOM_ACTOR_GROWTH_H
#define SOM_ACTOR_GROWTH_H

#include "system/state.h"

/* The points of a hero with a kind of weapon as a percentage of what his next level takes. */
u8 StatusSkillPercent(const Actor *hero, u8 points, int weapon_kind);
void StatusSkillForAll(const Actor *enemy, Actor *winner);      /* for a beaten enemy: points for the weapon in hand */
void StatusExperienceForAll(const Actor *enemy);                /* and experience, with new levels */

#endif
