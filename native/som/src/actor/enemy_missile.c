/* enemy_missile.c: a thing a boss sends out: it opens, flies up, comes down on a character and bursts. */
#include "actor/enemy_missile.h"

#include "actor/actor.h"
#include "actor/actor_move.h"
#include "actor/actor_strikes.h"
#include "actor/boss_scripts.h"

enum { MISSILE_START, MISSILE_OPENS, MISSILE_FLIES, MISSILE_BURSTS };
enum { ANIMATION_OPENS = 0x10C, ANIMATION_FLIES = 0x10D, ANIMATION_BURSTS = 0x10E };
enum { FIRST_HEIGHT = 16, FIRST_RISE = 30 };

/*
 * @routine C2:89F2 EnemyMissileOpen
 * WHAT IT DOES: Waits for the opening animation to end, then lets the missile fly up.
 */
static void EnemyMissileOpen(Actor *a)
{
    if (a->boss.animation_runs != 0)
        return;
    a->boss.state = MISSILE_FLIES;
    ActorSetAnimation(a, ANIMATION_FLIES);
    set_whole(&a->boss.altitude, FIRST_HEIGHT);
    set_whole(&a->boss.rise, FIRST_RISE);
    missile_own(a)->was_rising = true;
    a->boss.move_routine = ActorMoveFree;
}

/*
 * @routine C2:89E1 EnemyMissileStart
 * WHAT IT DOES: Brings the missile into play with its opening animation.
 */
static void EnemyMissileStart(Actor *a)
{
    boss_show(a, true);
    a->boss.state = MISSILE_OPENS;
    ActorSetAnimation(a, ANIMATION_OPENS);
    EnemyMissileOpen(a);
}

/*
 * @routine C2:8A19 EnemyMissileFly
 * WHAT IT DOES: The missile flies up; in the first frame in which it falls it is put over its character, and on the ground
 * it bursts.
 */
static void EnemyMissileFly(Actor *a)
{
    EnemyMissileOwn *own = missile_own(a);
    bool rises = a->boss.rise >= 0;

    if (!rises && own->was_rising) {
        set_whole(&a->boss.place_x, own->target->x);
        set_whole(&a->boss.place_y, own->target->y);
    }
    own->was_rising = rises;
    if (whole(a->boss.altitude) != 0)
        return;
    a->boss.state = MISSILE_BURSTS;
    ActorSetAnimation(a, ANIMATION_BURSTS);
    a->boss.move_routine = NULL;
    own->has_touched = false;
}

/*
 * @routine C2:8A53 EnemyMissileBurst
 * WHAT IT DOES: The burst, which touches the characters once and ends with its animation. Like a hit, the fall of the one
 * who sent it ends the trying. True when it is over.
 */
static bool EnemyMissileBurst(Actor *a)
{
    EnemyMissileOwn *own = missile_own(a);

    if (!own->has_touched && ActorMissileIsOver(a) != NULL)
        own->has_touched = true;
    return a->boss.animation_runs == 0;
}

/*
 * @routine C2:89D1 EnemyMissileUpdate
 * WHAT IT DOES: Runs the missile's state for this frame.
 */
bool EnemyMissileUpdate(Actor *a)
{
    switch (a->boss.state) {
    case MISSILE_START:
        EnemyMissileStart(a);
        return false;
    case MISSILE_OPENS:
        EnemyMissileOpen(a);
        return false;
    case MISSILE_FLIES:
        EnemyMissileFly(a);
        return false;
    default:                    /* MISSILE_BURSTS */
        return EnemyMissileBurst(a);
    }
}
