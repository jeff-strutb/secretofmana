/* wall_pupils.c: the pupils of the wall's eyes: they look at the target and do what the wall orders the eye to do. */
#include "actor/wall_enemy.h"

#include "actor/actor.h"
#include "actor/actor_math.h"
#include "actor/magic_shows.h"
#include "engine/spell_levels.h"
#include "menu/actor_values.h"
#include "plus/plus.h"
#include "sprite/script_run.h"

/* The states of a pupil. */
enum { PUPIL_STARTS, PUPIL_WATCHES, PUPIL_ACTS };

enum {
    ANIMATION_WATCHES = 0x11B, ANIMATION_OPENS = 0x11C, ANIMATION_SHUTS = 0x11D,
    ASIDE = 24, BELOW = 18,             /* where a pupil is in its eye */
    SENT_FROM = 24,                     /* right of the left eye, left of the right one */
    WALL_TARGET = HEROES + TURN_WALL + 1    /* as in spell_targets */
};

/*
 * @routine C2:82C0 EnemyWallEyeSend
 * WHAT IT DOES: Sends out something from the eye at the pupil's target, which it can hit anew.
 */
static void send_out(Actor *a, u8 kind, int x)
{
    Actor *eye = a->boss.owner;

    eye->has_hit = 0;
    StatusActorSetWeapon(eye, kind);
    EnemyMakeSpellActor(eye, kind, a->boss.nearest_hero, x, 0);
}

/* The eye, not its pupil, casts a spell on one target. */
static void cast(Actor *eye, u8 spell, u8 target)
{
    eye->spell = spell;
    eye->spell_target_count = 1;
    eye->spell_spirit = 0;
    eye->spell_targets[0] = target;
    eye->spell_targets[1] = 0;
    eye->spell_targets[2] = 0;
    if (MagicSpellCast(eye))
        ActorCastSpellNow(eye);
}

/*
 * @routine C2:81A9 EnemyWallLeftEyeOrder
 * @routine C2:81B9 EnemyWallEyeSend17
 * @routine C2:81C7 EnemyWallEyeSend0A
 * @routine C2:81D5 EnemyWallEyeCastOnWall
 * @routine C2:820D EnemyWallEyeSend10
 * WHAT IT DOES: Does one of the left eye's three acts: sends out one of two things, the second another for each form of the wall,
 * or casts a spell on the wall.
 */
static void left_eye_acts(Actor *a, int act)
{
    switch (act) {
    case 0:     send_out(a, 0x17, SENT_FROM); break;
    case 1:     send_out(a, a->boss.variant == 0 ? 0x0A : 0x10, SENT_FROM); break;
    default:    cast(a->boss.owner, 0x0B, WALL_TARGET); break;
    }
}

/*
 * @routine C2:8295 EnemyWallRightEyeOrder
 * @routine C2:82A4 EnemyWallEyeCast08
 * @routine C2:82AB EnemyWallEyeCast06
 * @routine C2:82B2 EnemyWallEyeCast13
 * @routine C2:82B9 EnemyWallEyeCast08Second
 * @routine C2:82E4 EnemyWallEyeCastOnTarget
 * WHAT IT DOES: Does one of the right eye's two acts: a spell on the eye's target, by the form of the wall. In a
 * "New Game +" the second of the first form is a beam that makes moogles.
 */
static void right_eye_acts(Actor *a, int act)
{
    static const u8 spells[2][2] = { { 0x08, 0x06 }, { 0x13, 0x08 } };
    Actor *eye = a->boss.owner;

    if (plus(PLUS_WALL_FACE_UNCRUSHABLE_BARRELS) && a->boss.variant == 0 && act == 1) {
        send_out(a, 0x0C, -SENT_FROM);
        return;
    }
    cast(eye, spells[a->boss.variant][act], (u8)(eye->boss.nearest_hero + 1));
}

/*
 * @routine C2:8322 EnemyWallPupilPlace
 * WHAT IT DOES: Puts a pupil in its eye, moved up to 8 dots to the side the target is on.
 */
static void keep_place(Actor *a)
{
    const Actor *eye = a->boss.owner;
    int aside = (eye->boss.look & LOOK_MIRROR_ACROSS) ? -ASIDE : ASIDE;
    int look_aside;

    a->boss.nearest_hero = eye->boss.nearest_hero;
    a->boss.hero_direction = eye->boss.hero_direction;
    look_aside = ActorCosine(a->boss.hero_direction * 4) / 32;
    walk_on_mark_low((u32)look_aside);
    set_whole(&a->boss.place_x, (s16)(whole(eye->boss.place_x) + aside + look_aside));
    set_whole(&a->boss.place_y, (s16)(whole(eye->boss.place_y) + BELOW));
}

/*
 * @routine C2:815D EnemyWallLeftPupilWatch
 * @routine C2:8249 EnemyWallRightPupilWatch
 * WHAT IT DOES: Looks at the target until the wall has an order for this eye, and takes that. With the wall the pupil goes.
 */
static bool watches(Actor *a, WallTurn eye)
{
    Actor *wall = wall_part_own(a)->wall;

    keep_place(a);
    if (wall->boss.state == WALL_GONE)
        return true;
    if (wall_own(wall)->order_for == eye) {
        wall_part_own(a)->act = wall_own(wall)->act;
        a->boss.state = PUPIL_ACTS;
        ActorSetAnimation(a, ANIMATION_OPENS);
        wall_own(wall)->order_for = TURN_WALL;
    }
    return false;
}

/*
 * @routine C2:8146 EnemyWallLeftPupilStart
 * @routine C2:8229 EnemyWallRightPupilStart
 * WHAT IT DOES: Brings a pupil into play; the right one's picture is turned over.
 */
static bool starts(Actor *a, WallTurn eye)
{
    a->state = 1;
    a->effect_done = 0;
    ActorSetAnimation(a, ANIMATION_WATCHES);
    if (eye == TURN_RIGHT_EYE)
        a->boss.look |= LOOK_MIRROR_ACROSS;
    set_whole(&a->boss.altitude, 0);
    a->boss.state = PUPIL_WATCHES;
    return watches(a, eye);
}

/*
 * @routine C2:8191 EnemyWallLeftPupilAct
 * @routine C2:827D EnemyWallRightPupilAct
 * WHAT IT DOES: When the opening animation is over, does what the wall has ordered.
 */
static void acts(Actor *a, WallTurn eye)
{
    if (a->boss.animation_runs != 0)
        return;
    a->boss.state = PUPIL_WATCHES;
    ActorSetAnimation(a, ANIMATION_SHUTS);
    if (eye == TURN_LEFT_EYE)
        left_eye_acts(a, wall_part_own(a)->act);
    else
        right_eye_acts(a, wall_part_own(a)->act);
}

static bool update(Actor *a, WallTurn eye)
{
    switch (a->boss.state) {
    case PUPIL_STARTS:  return starts(a, eye);
    case PUPIL_WATCHES: return watches(a, eye);
    case PUPIL_ACTS:    acts(a, eye); break;
    }
    return false;
}

/*
 * @routine C2:8138 EnemyWallLeftPupilUpdate
 * WHAT IT DOES: Runs the state of the left eye's pupil.
 */
bool EnemyWallLeftPupilUpdate(Actor *a)
{
    return update(a, TURN_LEFT_EYE);
}

/*
 * @routine C2:821B EnemyWallRightPupilUpdate
 * WHAT IT DOES: Runs the state of the right eye's pupil.
 */
bool EnemyWallRightPupilUpdate(Actor *a)
{
    return update(a, TURN_RIGHT_EYE);
}
