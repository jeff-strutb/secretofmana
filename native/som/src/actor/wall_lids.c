/* wall_lids.c: the two pictures that go with the wall's eyes and change as the eyes do. */
#include "actor/wall_enemy.h"

#include "actor/actor.h"
#include "data/data.h"
#include "data/tables.h"

/* The states of a picture; only the right one stays a frame longer than the wall. */
enum { LID_STARTS, LID_FOLLOWS, LID_ENDS };

enum { ANIMATION_LEFT = 0x12C, ANIMATION_RIGHT = 0x132, ANIMATION_RIGHT_ENDS = 0x133, EYE_PICTURES = 3 };

/* What both pictures begin with. */
static void starts(Actor *a, int animation)
{
    a->state = 1;
    a->effect_done = 0;
    ActorSetAnimation(a, animation);
    set_whole(&a->boss.altitude, 0);
    a->screen_y = 0x07FF;
    a->boss.state = LID_FOLLOWS;
}

/*
 * @routine C2:83B1 EnemyWallLeftLidPicture
 * @routine C2:842E EnemyWallRightLidPicture
 * WHAT IT DOES: Starts the animation that goes with what the eye shows now, if there is one.
 */
static void follow_eye(Actor *a, const u16le *pictures, const u16le *animations)
{
    int i;

    for (i = 0; i < EYE_PICTURES; i++) {
        if (data_at(SET_ACTOR_PICTURES, pictures[i]) == a->boss.owner->boss.picture) {
            ActorSetAnimation(a, animations[i]);
            return;
        }
    }
}

/*
 * @routine C2:839D EnemyWallLeftLidFollow
 * WHAT IT DOES: Changes with the left eye until the wall is gone.
 */
static bool follows_left(Actor *a)
{
    if (wall_part_own(a)->wall->boss.state == WALL_GONE)
        return true;
    follow_eye(a, data.enemy_wall_left_pictures, data.enemy_wall_left_animations);
    return false;
}

/*
 * @routine C2:8374 EnemyWallLeftLidUpdate
 * @routine C2:8380 EnemyWallLeftLidStart
 * WHAT IT DOES: Runs the picture that goes with the left eye.
 */
bool EnemyWallLeftLidUpdate(Actor *a)
{
    if (a->boss.state == LID_STARTS)
        starts(a, ANIMATION_LEFT);
    return follows_left(a);
}

/*
 * @routine C2:8403 EnemyWallRightLidFollow
 * WHAT IT DOES: Stays on the wall and changes with the right eye until the wall is gone.
 */
static void follows_right(Actor *a)
{
    const Actor *wall = wall_part_own(a)->wall;

    if (wall->boss.state == WALL_GONE) {
        ActorSetAnimation(a, ANIMATION_RIGHT_ENDS);
        a->boss.state = LID_ENDS;
        return;
    }
    set_whole(&a->boss.place_x, whole(wall->boss.place_x));
    set_whole(&a->boss.place_y, whole(wall->boss.place_y));
    follow_eye(a, data.enemy_wall_right_pictures, data.enemy_wall_right_animations);
}

/*
 * @routine C2:83D8 EnemyWallRightLidUpdate
 * @routine C2:83E6 EnemyWallRightLidStart
 * @routine C2:842C EnemyWallRightLidEnd
 * WHAT IT DOES: Runs the picture that goes with the right eye.
 */
bool EnemyWallRightLidUpdate(Actor *a)
{
    if (a->boss.state == LID_ENDS)
        return true;
    if (a->boss.state == LID_STARTS)
        starts(a, ANIMATION_RIGHT);
    follows_right(a);
    return false;
}
