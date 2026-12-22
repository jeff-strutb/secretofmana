/* actor_motion.c: moving a big enemy by its speed, with walls and characters in the way. */
#include "actor/actor_move.h"

static bool is_blocked(Actor *a) { return ActorTouchesWall(a) || ActorTouchesHero(a); }

static void add_to(s32 *place, s32 step) { *place = (s32)((u32)*place + (u32)step); }

static void take_from(s32 *place, s32 step) { *place = (s32)((u32)*place - (u32)step); }

static s32 whole_dots(s32 speed) { return (s32)((u32)speed & 0xFFFF0000); }

/* First across, then down. A step into a wall or a character is taken back, and one that slides then tries to get on a little
   along the other way. */
static void move(Actor *a, s32 step_x, s32 step_y, bool slides)
{
    add_to(&a->boss.place_x, step_x);
    if (is_blocked(a)) {
        take_from(&a->boss.place_x, step_x);
        if (slides)
            ActorSlideDown(a);
    }
    add_to(&a->boss.place_y, step_y);
    if (is_blocked(a)) {
        take_from(&a->boss.place_y, step_y);
        if (slides)
            ActorSlideAcross(a);
    }
}

/*
 * @routine C2:0A47 ActorMoveChoosing
 * WHAT IT DOES: Moves an actor by its speed in whole dots; the caller says whether it slides.
 */
void ActorMoveChoosing(Actor *a, bool slides)
{
    move(a, whole_dots(a->boss.speed_x), whole_dots(a->boss.speed_y), slides);
}

/*
 * @routine C2:36BC ActorMoveWhole
 * WHAT IT DOES: Moves an actor by its speed in whole dots and lets it slide along what is in its way.
 */
void ActorMoveWhole(Actor *a)
{
    ActorMoveChoosing(a, true);
}

/*
 * @routine C2:36FF ActorMoveFine
 * WHAT IT DOES: The same with the fractions of a dot.
 */
void ActorMoveFine(Actor *a)
{
    move(a, a->boss.speed_x, a->boss.speed_y, true);
}

/*
 * @routine C2:3F4C ActorMoveFree
 * WHAT IT DOES: Moves an actor by its speed in whole dots, through everything. The ground under it is still looked up, but
 * what is found does not stop it.
 */
void ActorMoveFree(Actor *a)
{
    add_to(&a->boss.place_x, whole_dots(a->boss.speed_x));
    add_to(&a->boss.place_y, whole_dots(a->boss.speed_y));
    ActorTouchesWall(a);
}
