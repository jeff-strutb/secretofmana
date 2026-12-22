/* holder_release.c: a boss that holds a character lets him go. */
#include "engine/object_rest.h"

#include "engine/objects.h"

/*
 * @routine C2:EFBE EnemyHolderRelease
 * WHAT IT DOES: Lets the character go whom the boss holds, when the boss is beaten: he is seen again, and his ailment ends with the next
 * turn of its timer.
 */
void EnemyHolderRelease(Actor *boss)
{
    Actor *hero = &g.actors[boss->boss.nearest_hero];

    hero->ailment_timers[TIMER_DOWN] = 1;
    hero->look_flags &= (u8)~OBJECT_HIDDEN;
}
