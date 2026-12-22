/* enemy_circler.c: a thing that circles round a boss: its two angles and its place on the circle. */
#include "actor/enemy_circler.h"

#include "actor/actor_math.h"
#include "sprite/script_run.h"

enum { ANGLE_ACROSS_STEP = 42, ANGLE_DOWN_STEP = 32 };

/* The middle's place, the part's own offset, and a sine or cosine times the radius. The original added the three with one
   carry, so that a carry out of the first sum of 16 bits makes the place one dot larger: that is so whenever a number
   below 0 and one that is larger without its sign meet. */
static s16 place_on_circle(s32 wave, s16 offset, s16 middle)
{
    u32 sum = (u32)(u16)(wave >> 8) + (u16)offset;

    return (s16)(sum + (sum >> 16) + (u16)middle);
}

/*
 * @routine C2:649D EnemyCirclerTurn
 * WHAT IT DOES: Turns the circling part on by one frame. The angle for the way across goes on by 42 of 1024, the one for the
 * way down by 32, so the two drift apart and the circle keeps changing its shape.
 */
void EnemyCirclerTurn(Actor *a)
{
    EnemyCirclerOwn *own = circler_own(a);

    own->angle_across += ANGLE_ACROSS_STEP;
    own->angle_down += ANGLE_DOWN_STEP;
}

/*
 * @routine C2:64BE EnemyCirclerPlace
 * WHAT IT DOES: Puts the circling part at its place round the boss.
 */
void EnemyCirclerPlace(Actor *a)
{
    const EnemyCirclerOwn *own = circler_own(a);
    const Actor *boss = own->boss;
    s32 across = ActorSine(own->angle_across) * own->radius;
    s32 down = ActorCosine(own->angle_down) * own->radius;

    set_whole(&a->boss.place_x, place_on_circle(across, own->middle_x, whole(boss->boss.place_x)));
    walk_on_mark_word((u32)down);
    set_whole(&a->boss.place_y, place_on_circle(down, own->middle_y, whole(boss->boss.place_y)));
}
