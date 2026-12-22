/* wall_eyes.c: the two eyes of the wall: they open, watch the characters with it, shut when hit and may come back. */
#include "actor/wall_enemy.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "data/tables.h"
#include "menu/record_setup.h"

/* The states of an eye. */
enum { EYE_STARTS, EYE_WAITS, EYE_OPEN, EYE_SHUT, EYE_BEATEN };

enum {
    ANIMATION_NONE = 0, ANIMATION_OPEN = 0x118, ANIMATION_OPENS = 0x11A, ANIMATION_SHUTS = 0x12E,
    ASIDE = 64, BELOW = 16              /* how far an eye is from the wall's middle */
};

static void go_to_state(Actor *a, u16 state, int animation)
{
    a->boss.state = state;
    ActorSetAnimation(a, animation);
    a->boss.frames = 0;
}

/* The place of an eye beside the wall; `aside` is below 0 for the left one. */
static void keep_place(Actor *a, int aside)
{
    const Actor *wall = a->boss.owner;

    set_whole(&a->boss.place_x, (s16)(whole(wall->boss.place_x) + aside));
    set_whole(&a->boss.place_y, (s16)(whole(wall->boss.place_y) + BELOW));
}

/*
 * @routine C2:7F3C EnemyWallLeftEyeWait
 * @routine C2:808B EnemyWallRightEyeWait
 * WHAT IT DOES: Waits 60 frames, then opens the eye.
 */
static void waits(Actor *a)
{
    if (a->boss.frames >= 60)
        go_to_state(a, EYE_OPEN, ANIMATION_OPENS);
}

/*
 * @routine C2:7ED5 EnemyWallLeftEyeStart
 * @routine C2:801B EnemyWallRightEyeStart
 * WHAT IT DOES: Brings an eye into play, still empty, makes its pupil and gives it the values it fights with, by the wall's
 * form. The right eye's picture is turned over.
 * HOW: The eyes start with the wall, when there are free actors for the pupils.
 */
static void starts(Actor *a, bool right)
{
    Actor *pupil;

    a->state = 1;
    a->effect_done = 0;
    a->body_list_made[0].tile = 0;
    a->body_list_made[0].look = 0x30;
    if (right)
        a->boss.look |= LOOK_MIRROR_ACROSS;
    ActorSetAnimation(a, ANIMATION_NONE);
    set_whole(&a->boss.altitude, 0);
    a->boss.state = EYE_WAITS;
    a->lift &= 0x00FF;
    a->colour_pace = 0;
    a->height = 0;
    a->has_shadow = false;
    a->facing = 1;

    pupil = ActorMake(right ? EnemyWallRightPupilUpdate : EnemyWallLeftPupilUpdate, 0x3901);
    pupil->boss.owner = a;
    pupil->boss.variant = a->boss.variant;
    wall_part_own(pupil)->wall = a->boss.owner;
    EnemySetUpRecord(a, data.enemy_wall_eye_values[a->boss.owner->boss.variant]);
    waits(a);
}

/*
 * @routine C2:7FE5 EnemyWallEyeHit
 * WHAT IT DOES: Shuts an eye that has been hit.
 */
static bool check_hit(Actor *a)
{
    ActorTakeSecondMark(a);
    if (!ActorWasStruck(a))
        return false;
    go_to_state(a, EYE_SHUT, ANIMATION_SHUTS);
    g.fight_over = false;
    return true;
}

/*
 * @routine C2:7F54 EnemyWallLeftEyeOpen
 * @routine C2:80A3 EnemyWallRightEyeOpen
 * WHAT IT DOES: The eye is open, keeps its place beside the wall and looks where the wall looks, until it is hit. With the wall
 * it goes too.
 */
static bool is_open(Actor *a, int aside)
{
    const Actor *wall = a->boss.owner;

    if (wall->boss.state == WALL_GONE)
        return true;
    if (!check_hit(a)) {
        keep_place(a, aside);
        a->boss.nearest_hero = wall->boss.nearest_hero;
        a->boss.hero_direction = wall->boss.hero_direction;
    }
    return false;
}

/*
 * @routine C2:7F8A EnemyWallLeftEyeShut
 * @routine C2:80D9 EnemyWallRightEyeShut
 * WHAT IT DOES: The eye is shut for 24 frames after a hit; then it opens again or, beaten, is no longer seen.
 */
static void is_shut(Actor *a)
{
    if (a->boss.frames < 24)
        return;
    if (a->condition & AILMENT_DEAD)
        go_to_state(a, EYE_BEATEN, ANIMATION_NONE);
    else
        go_to_state(a, EYE_OPEN, ANIMATION_OPEN);
}

/*
 * @routine C2:7FB5 EnemyWallLeftEyeBeaten
 * @routine C2:8106 EnemyWallRightEyeBeaten
 * WHAT IT DOES: The eye is beaten, but keeps its place, as the wall may bring it back. With the wall it goes too.
 */
static bool is_beaten(Actor *a, int aside)
{
    keep_place(a, aside);
    if (a->boss.owner->boss.state == WALL_GONE)
        return true;
    if (!(a->condition & AILMENT_DEAD))
        a->boss.state = EYE_WAITS;
    return false;
}

static bool update(Actor *a, bool right)
{
    int aside = right ? ASIDE : -ASIDE;

    switch (a->boss.state) {
    case EYE_STARTS:    starts(a, right); break;
    case EYE_WAITS:     waits(a); break;
    case EYE_OPEN:      return is_open(a, aside);
    case EYE_SHUT:      is_shut(a); break;
    case EYE_BEATEN:    return is_beaten(a, aside);
    }
    return false;
}

/*
 * @routine C2:7EC3 EnemyWallLeftEyeUpdate
 * WHAT IT DOES: Runs the state of the wall's left eye.
 */
bool EnemyWallLeftEyeUpdate(Actor *a)
{
    return update(a, false);
}

/*
 * @routine C2:8009 EnemyWallRightEyeUpdate
 * WHAT IT DOES: Runs the state of the wall's right eye.
 */
bool EnemyWallRightEyeUpdate(Actor *a)
{
    return update(a, true);
}
