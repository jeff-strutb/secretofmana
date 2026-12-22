/* The boss picture on the turning layer: the slow change of its size, and the end of its follower. */
#include "som.h"

/*
 * @routine C2:8997 EnemyZoomFollowerEnd
 * WHAT IT DOES: Last state of the actor that keeps a boss's picture on the turning layer: it is finished.
 * HOW: Hands back carry set, which takes the actor away.
 * WAITS: no.
 * Entry: nothing. Exit: true, the actor is done.
 */
bool EnemyZoomFollowerEnd(void)
{
    return true;
}

/*
 * @routine C2:8999 EnemyZoomStep
 * WHAT IT DOES: Moves the picture's size one step the way this kind of follower goes.
 * HOW: The variant in the actor's record ($42) picks the routine: 0 lets the size number rise, 1 lets it
 * fall.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyZoomStep(u16 self)
{
    EnemyZoomDirectionTable((u16)(rd16(actor_variant + self) << 1));
}

/*
 * @routine C2:89A5 EnemyZoomRaise
 * WHAT IT DOES: Raises the size number by one until it is at its goal. A higher number draws a smaller
 * picture.
 * HOW: The number is $B4 of the record, the goal $B8. At or past the goal it is set to the goal.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyZoomRaise(void)
{
    u16 self = rd16(actor_now);
    u16 size = rd16(actor_start_routine + self);

    if (size < rd16(actor_attack_choice + self)) {
        inc16(actor_start_routine + self);
        return;
    }
    wr16(actor_start_routine + self, rd16(actor_attack_choice + self));
}

/*
 * @routine C2:89BA EnemyZoomLower
 * WHAT IT DOES: Lowers the size number by one until it is at its goal, so that the picture grows.
 * HOW: The number is $B4 of the record, the goal $B8. At or below the goal it is set to the goal.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyZoomLower(void)
{
    u16 self = rd16(actor_now);
    u16 size = rd16(actor_start_routine + self);

    if (size > rd16(actor_attack_choice + self)) {
        dec16(actor_start_routine + self);
        return;
    }
    wr16(actor_start_routine + self, rd16(actor_attack_choice + self));
}
