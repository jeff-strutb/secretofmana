/* enemy_zoom.c: the slow change of the size of a boss's picture on the turning layer. */
#include "actor/zoom_boss.h"

enum { SHRINKS = 0 };                       /* boss.variant of the first form; the second grows */

/*
 * @routine C2:89A5 EnemyZoomRaise
 * WHAT IT DOES: Raises the size number by one until it is at its goal, so that the picture shrinks. One that is past the
 * goal is put there at once.
 */
static void raise(ZoomFollowerOwn *own)
{
    own->size = own->size < own->size_goal ? (u16)(own->size + 1) : own->size_goal;
}

/*
 * @routine C2:89BA EnemyZoomLower
 * WHAT IT DOES: Lowers the size number by one until it is at its goal, so that the picture grows. One that is past the goal
 * is put there at once.
 */
static void lower(ZoomFollowerOwn *own)
{
    own->size = own->size > own->size_goal ? (u16)(own->size - 1) : own->size_goal;
}

/*
 * @routine C2:8999 EnemyZoomStep
 * WHAT IT DOES: Moves the picture's size one step the way this form goes.
 */
void EnemyZoomStep(Actor *follower)
{
    if (follower->boss.variant == SHRINKS)
        raise(zoom_follower_own(follower));
    else
        lower(zoom_follower_own(follower));
}
