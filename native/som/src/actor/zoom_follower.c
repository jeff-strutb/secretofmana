/* zoom_follower.c: the actor that keeps a boss's picture on the turning layer: its place, its size and its throbbing. */
#include "actor/zoom_boss.h"

#include "actor/actor.h"
#include "actor/actor_math.h"
#include "sprite/script_run.h"
#include "video/video.h"

enum { STARTS, FOLLOWS, ENDS };             /* boss.state */
enum { BOSS_GONE = 6 };                     /* the boss's last state */
enum { ABOVE = 16 };                        /* dots the picture stands higher than the boss */
enum { OUTSIDE_IS_TILE_0 = 2 };             /* picture.ground.outside */

/* What is added to the size in this frame: a wave, deeper and four times as fast while the boss is struck. */
static s16 throb(ZoomFollowerOwn *own, bool struck)
{
    int wave = ActorSine(own->throb);

    own->throb += struck ? 0x100 : 0x40;
    return (s16)(wave / (struck ? 15 : 30));
}

/*
 * @routine C2:88D0 EnemyZoomFollowerFollow
 * WHAT IT DOES: Keeps the picture on the boss, brings its size to the goal and makes it throb; when the boss has come to its
 * last state it shows a last animation.
 * HOW: The original works out a turned picture here too, but the angle always is 0: across and down get the size, the other
 * two numbers are 0. Whoever makes the picture of a layer (ActorMakePicture) sends the layer with these numbers.
 */
static void follow(Actor *a)
{
    ZoomFollowerOwn *own = zoom_follower_own(a);
    Actor *boss = a->boss.owner;
    s16 size;

    set_whole(&a->boss.place_x, whole(boss->boss.place_x));
    set_whole(&a->boss.place_y, (s16)(whole(boss->boss.place_y) - ABOVE));
    EnemyZoomStep(a);

    size = (s16)(own->size + throb(own, zoom_boss_own(boss)->struck));
    g.turn.a = size;
    g.turn.b = 0;
    g.turn.c = 0;
    g.turn.d = size;
    walk_on_mark_word(0);                   /* the last product, sine times size; can be the last before a script's test */

    if (boss->boss.state == BOSS_GONE) {
        a->boss.state = ENDS;
        ActorSetAnimation(a, 0x17B);
    }
}

/*
 * @routine C2:8891 EnemyZoomFollowerStart
 * WHAT IT DOES: Brings the actor into play, with the size at its goal at once, and sets the turning layer up.
 */
static void start(Actor *a)
{
    ZoomFollowerOwn *own = zoom_follower_own(a);

    a->state = 1;
    a->effect_done = 0;
    a->boss.state = FOLLOWS;
    ActorSetAnimation(a, 0x10F);
    own->throb = 0;
    own->size = own->size_goal;
    g.turn.centre_x = 48;
    g.turn.centre_y = 32;
    picture.ground.outside = OUTSIDE_IS_TILE_0;
    picture.ground.flip_x = false;
    picture.ground.flip_y = false;
}

/*
 * @routine C2:8883 EnemyZoomFollowerUpdate
 * @routine C2:8997 EnemyZoomFollowerEnd
 * WHAT IT DOES: Runs the state of the actor that draws the boss on the turning layer; it starts and follows in the same
 * frame, and is gone in the frame after the boss's last state has begun.
 */
bool EnemyZoomFollowerUpdate(Actor *a)
{
    if (a->boss.state == ENDS)
        return true;
    if (a->boss.state == STARTS)
        start(a);
    follow(a);
    return false;
}
