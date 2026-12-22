/* marksman_shot.c: the shot of the boss that shoots along a row: it steers itself towards a character and bursts on him. */
#include "actor/enemy_marksman.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/actor_move.h"
#include "actor/actor_strikes.h"
#include "actor/actor_tiles.h"
#include "actor/boss_scripts.h"

enum { SHOT_START, SHOT_FLIES, SHOT_BURSTS };
enum { MIRRORED = LOOK_MIRROR_ACROSS | LOOK_MIRROR_DOWN };

/*
 * @routine C2:7464 EnemyMarksmanShotStart
 * WHAT IT DOES: Brings the shot into play. It flies through everything.
 */
static void EnemyMarksmanShotStart(Actor *a)
{
    a->boss.state = SHOT_FLIES;
    ActorSetAnimation(a, 0x104);
    boss_show(a, true);
    a->boss.move_routine = ActorMoveFree;
}

/*
 * @routine C2:7480 EnemyMarksmanShotFly
 * WHAT IT DOES: Steers the shot towards its character, at 4 dots a frame each way at most, turns its picture the way it
 * flies, and lets it burst when it hits or when the boss has fallen.
 * HOW: A slip of the original: when the boss has fallen, the burst is started on him and not on the shot, which stays as it is
 * until its animation is over.
 */
static void EnemyMarksmanShotFly(Actor *a)
{
    int way;
    Actor *bursts;

    a->boss.hero_direction = (u16)ActorHeroDirection8(a, a->boss.nearest_hero);
    ActorSpeedUpTowards(a, 4, data.marksman_shot_steering);
    way = ActorDirectionOf8(0, 0, whole(a->boss.speed_x), whole(a->boss.speed_y));
    ActorSetAnimation(a, data.marksman_shot_animations[way]);
    a->boss.look = (u16)((a->boss.look & ~MIRRORED) | data.marksman_shot_mirrors[way]);
    a->screen_y = whole(a->boss.place_y);

    bursts = ActorMissileIsOver(a);
    if (bursts == NULL)
        return;
    ActorSetAnimation(bursts, 0x15C);
    ActorTilesLoad(0x27);
    a->boss.state = SHOT_BURSTS;
    a->boss.move_routine = NULL;
}

/*
 * @routine C2:7456 EnemyMarksmanShotUpdate
 * @routine C2:74EE EnemyMarksmanShotBurst
 * WHAT IT DOES: Runs the shot; true when the animation of its burst is over.
 */
bool EnemyMarksmanShotUpdate(Actor *a)
{
    switch (a->boss.state) {
    case SHOT_START:
        EnemyMarksmanShotStart(a);
        return false;
    case SHOT_FLIES:
        EnemyMarksmanShotFly(a);
        return false;
    default:                    /* SHOT_BURSTS */
        return a->boss.animation_runs == 0;
    }
}
