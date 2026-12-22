/* actor_step.c: what every big enemy does when it is shown: its movement, its height, and the turn of the small ones. */
#include "actor/actor.h"

#include "actor/actor_drawing.h"

/*
 * @routine C2:1226 ActorFall
 * WHAT IT DOES: Moves an actor up or down through the air and lets the pull of the ground work on its speed.
 * HOW: Below the ground height and speed become 0. The pull is added afterwards, also on the ground.
 */
static void fall(Actor *a)
{
    a->boss.altitude = (s32)((u32)a->boss.altitude + (u32)a->boss.rise);
    if (a->boss.altitude < 0) {
        a->boss.altitude = 0;
        a->boss.rise = 0;
    }
    a->boss.rise = (s32)((u32)a->boss.rise + (u32)g.leap_pull);
}

/*
 * @routine C2:11F4 ActorStep
 * WHAT IT DOES: Moves an actor for one frame, unless something holds it still.
 * HOW: One that falls does so whatever happens. The movement is left out while the story or a text halts the actors, and
 * while the picture of a spell is on this one.
 */
void ActorStep(Actor *a)
{
    if (a->boss.flags & ACTOR_FALLS)
        fall(a);
    if (g.event_flags[FLAG_ACTORS_HALTED] & 1)
        return;
    if (g.text_status.map_changed)
        return;
    if (a->effect == EFFECT_ON_TARGET)
        return;
    if (a->boss.move_routine != NULL)
        a->boss.move_routine(a);
}

/*
 * @routine C2:133F ActorStepBetween
 * @routine C2:0250 ActorStepBetweenFar
 * WHAT IT DOES: Moves and draws the actors that have a turn every second time, so that they flicker instead of taking
 * sprites from the others. Behind a menu all are handled, and it is still the same one's turn afterwards.
 */
void ActorStepBetween(void)
{
    enum { ITS_TURN = 2 };

    for (int i = HEROES; i < ACTORS; i++) {
        Actor *a = &g.actors[i];

        if (a->boss.every_other_frame == 0)
            continue;
        if (!g.menu_draws) {
            a->boss.every_other_frame ^= ITS_TURN;
            if (!(a->boss.every_other_frame & ITS_TURN))
                continue;
        }
        ActorStep(a);
        ActorShow(a);
    }
}
