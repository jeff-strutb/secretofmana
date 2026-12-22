/* grabber_shot.c: what the lifting boss sends out: a short picture at its place, and a shot that follows a character. */
#include "actor/enemy_grabber.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_move.h"
#include "actor/actor_strikes.h"
#include "actor/boss_scripts.h"

enum { NEW, UNDER_WAY };        /* the states of both */

/*
 * @routine C2:6C9F EnemyGrabberPuffUpdate
 * @routine C2:6CAB EnemyGrabberPuffStart
 * @routine C2:6CC2 EnemyGrabberPuffWait
 * WHAT IT DOES: Runs the short picture at the boss's place, in front of everything; true when its 38 frames are over.
 */
bool EnemyGrabberPuffUpdate(Actor *a)
{
    enum { IN_FRONT = 0x7FF, FRAMES = 38 };

    if (a->boss.state == NEW) {
        a->boss.state = UNDER_WAY;
        ActorSetAnimation(a, 0xD9);
        boss_show(a, true);
        a->screen_y = IN_FRONT;
    }
    return a->boss.frames >= FRAMES;
}

/*
 * @routine C2:6DAE EnemyGrabberShotFly
 * WHAT IT DOES: Steers the shot towards the character, at 2 dots a frame each way at most, until it hits. True then.
 * HOW: The original has a count that looks meant to steer it only every third frame, but its test is the wrong way round, so
 * the shot is steered in every frame.
 */
static bool EnemyGrabberShotFly(Actor *a)
{
    a->boss.hero_direction = (u16)ActorHeroDirection8(a, a->boss.nearest_hero);
    ActorSpeedUpTowards(a, 2, data.grabber_shot_steering);
    a->screen_y = whole(a->boss.place_y);
    return ActorMissileIsOver(a) != NULL;
}

/*
 * @routine C2:6D7D EnemyGrabberShotStart
 * WHAT IT DOES: Brings the shot into play, on the ground the character is on. It flies through everything.
 */
static void EnemyGrabberShotStart(Actor *a)
{
    a->boss.state = UNDER_WAY;
    ActorSetAnimation(a, 0xE5);
    set_whole(&a->boss.altitude, 0);
    boss_show(a, true);
    a->plane = boss_target(a)->plane;
    a->boss.move_routine = ActorMoveFree;
}

/*
 * @routine C2:6D6F EnemyGrabberShotUpdate
 * WHAT IT DOES: Runs the shot; true when it may go.
 */
bool EnemyGrabberShotUpdate(Actor *a)
{
    if (a->boss.state == NEW)
        EnemyGrabberShotStart(a);
    return EnemyGrabberShotFly(a);
}
