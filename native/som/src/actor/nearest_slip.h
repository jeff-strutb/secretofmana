/* nearest_slip.h: a slip that the boss with the rider and the hovering one share (rider_boss.c, hover_enemy.c),
   and the enemy of two parts with them (enemy_two_part.c). */
#ifndef SOM_ACTOR_NEAREST_SLIP_H
#define SOM_ACTOR_NEAREST_SLIP_H

#include "system/state.h"

/* Notes the nearest character; true if it is the boss that keeps the number. The original takes the record its search ends
   with for the boss's own, and that is the third character's if he is not in play or has fallen. The boss then stays after
   whom it was after, and the number spoils the seventh piece of the third character's body until he gets a new picture. */
static inline bool boss_notes_nearest(Actor *a, int nearest)
{
    Actor *third = &g.actors[HEROES - 1];

    if (third->state == 1 && !(third->condition & AILMENT_DEAD)) {
        a->boss.nearest_hero = (u16)nearest;
        return true;
    }
    third->body_list_made[6].y = (s8)nearest;
    third->body_list_made[6].tile = 0;
    return false;
}

#endif
