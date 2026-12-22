/* enemy_thrower.c: a great enemy that comes in two forms, throws a missile that steers itself, and has a thing standing by. */
#include "actor/enemy_thrower.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_companions.h"
#include "actor/actor_move.h"
#include "actor/actor_strikes.h"
#include "actor/boss_scripts.h"

enum { STANDBY_START, STANDBY_WAITS, STANDBY_WATCHES, STANDBY_STAYS };
enum { THROWN_START, THROWN_FLIES };
enum { UP = 6 };                /* a direction out of eight */

/*
 * @routine C2:3E69 EnemyThrowerStandbyWatch
 * WHAT IT DOES: Changes the picture once the actors are no longer held still.
 */
static void EnemyThrowerStandbyWatch(Actor *a)
{
    if (g.event_flags[FLAG_ACTORS_HALTED] & 1)
        return;
    a->boss.state = STANDBY_STAYS;
    ActorSetAnimation(a, 0xE6);
}

/*
 * @routine C2:3E5A EnemyThrowerStandbyWait
 * WHAT IT DOES: Lets 16 frames go by.
 */
static void EnemyThrowerStandbyWait(Actor *a)
{
    if (a->boss.frames >= 16)
        a->boss.state = STANDBY_WATCHES;
}

/*
 * @routine C2:3E37 EnemyThrowerStandbyStart
 * WHAT IT DOES: First frame of the actor that stands by: its fixed place, its picture and a small shadow.
 */
static void EnemyThrowerStandbyStart(Actor *a)
{
    set_whole(&a->boss.place_x, 334);
    set_whole(&a->boss.place_y, 318);
    a->boss.state = STANDBY_WAITS;
    boss_show(a, true);
    ActorSetAnimation(a, 0xE7);
    ActorMakeShadow(a, 1);
    EnemyThrowerStandbyWait(a);
}

/*
 * @routine C2:3E27 EnemyThrowerStandbyUpdate
 * @routine C2:3E7D EnemyThrowerStandbyStay
 * WHAT IT DOES: The state routine of the actor the first form brings along. It never goes; in its last state it just stays.
 */
static bool EnemyThrowerStandbyUpdate(Actor *a)
{
    switch (a->boss.state) {
    case STANDBY_START:
        EnemyThrowerStandbyStart(a);
        break;
    case STANDBY_WAITS:
        EnemyThrowerStandbyWait(a);
        break;
    case STANDBY_WATCHES:
        EnemyThrowerStandbyWatch(a);
        break;
    case STANDBY_STAYS:
        break;
    }
    return false;
}

/*
 * @routine C2:3D48 EnemyThrowerStartFirstLook
 * @routine C2:3D4B EnemyThrowerStart
 * WHAT IT DOES: Start of this enemy: its first form brings an actor of its own along.
 * HOW: The first of the two, only in the US version, just named the bank of its pictures.
 */
void EnemyThrowerStart(Actor *a)
{
    if (a->boss.variant == 0)
        ActorMake(EnemyThrowerStandbyUpdate, 0x2901);
}

/*
 * @routine C2:3D5A EnemyThrowerChooseMove
 * WHAT IT DOES: Picks the enemy's next move. With the nearest character close by it is, one time in three, one of two
 * scripts, the first of them one time in three; else the script for the character's direction.
 */
const u8 *EnemyThrowerChooseMove(Actor *a)
{
    ActorLookAtNearestEight(a);
    if (ActorNearnessOfHero(a, a->boss.nearest_hero) < 2 && ActorRandom(2) == 0)
        return boss_script(data.thrower_scripts, ActorRandom(2) == 0 ? THROWER_NEAR_SELDOM : THROWER_NEAR_OFTEN);
    return boss_script_by_direction(data.thrower_moves, a);
}

/*
 * @routine C2:3D98 EnemyThrowerAttackFirst
 * WHAT IT DOES: The first form's attack: none for a character above it. Far away it is a spell one time in three, else
 * the missile; at middle distance always the same; near by the script for the character's direction.
 */
static const u8 *EnemyThrowerAttackFirst(Actor *a)
{
    int far;

    ActorLookAtNearestEight(a);
    if (a->boss.hero_direction == UP)
        return NULL;
    far = ActorNearnessOfHero(a, a->boss.nearest_hero);
    if (far >= 4)
        return boss_script(data.thrower_scripts, ActorRandom(2) == 0 ? THROWER_FAR_SPELL : THROWER_FAR_THROW);
    if (far >= 3)
        return boss_script(data.thrower_scripts, THROWER_MIDDLE);
    return boss_script_by_direction(data.thrower_near_attacks, a);
}

/*
 * @routine C2:3DDB EnemyThrowerAttackSecond
 * WHAT IT DOES: The second form's attack: far away the missile two times in three, else one of two from a list; at middle
 * distance one of two from another list; near by the script for the character's direction.
 */
static const u8 *EnemyThrowerAttackSecond(Actor *a)
{
    int far;

    ActorLookAtNearestEight(a);
    far = ActorNearnessOfHero(a, a->boss.nearest_hero);
    if (far >= 3) {
        if (ActorRandom(2) == 0)
            return boss_script_by_chance(data.thrower_far_attacks, 2);
        return boss_script(data.thrower_scripts, THROWER_FAR_THROW);
    }
    if (far >= 2)
        return boss_script_by_chance(data.thrower_middle_attacks, 2);
    return boss_script_by_direction(data.thrower_near_attacks, a);
}

/*
 * @routine C2:3D8C EnemyThrowerChooseAttack
 * WHAT IT DOES: Picks the enemy's attack, for each of its two forms in another way.
 */
const u8 *EnemyThrowerChooseAttack(Actor *a)
{
    return a->boss.variant == 0 ? EnemyThrowerAttackFirst(a) : EnemyThrowerAttackSecond(a);
}

/*
 * @routine C2:3F12 EnemyThrownSteer
 * WHAT IT DOES: Turns the missile towards its character, at 4 dots a frame each way at most, and ends it when it hits.
 * HOW: The original has a count that looks meant to leave frames out, but its test is the wrong way round, so the missile
 * steers in every frame.
 */
static bool EnemyThrownSteer(Actor *a)
{
    a->boss.hero_direction = (u16)ActorHeroDirection8(a, a->boss.nearest_hero);
    ActorSpeedUpTowards(a, 4, data.thrown_steering);
    a->screen_y = whole(a->boss.place_y);
    return ActorMissileIsOver(a) != NULL;
}

/*
 * @routine C2:3EE4 EnemyThrownStart
 * WHAT IT DOES: First frame of the missile, on the same ground as the character it is after. It flies through everything.
 */
static void EnemyThrownStart(Actor *a)
{
    a->boss.state = THROWN_FLIES;
    ActorSetAnimation(a, 0x17);
    boss_show(a, true);
    a->plane = boss_target(a)->plane;
    a->boss.move_routine = ActorMoveFree;
}

/*
 * @routine C2:3ED6 EnemyThrownUpdate
 * WHAT IT DOES: The state routine of the missile; true when it is over.
 */
static bool EnemyThrownUpdate(Actor *a)
{
    if (a->boss.state == THROWN_START)
        EnemyThrownStart(a);
    return EnemyThrownSteer(a);
}

/*
 * @routine C2:3E7F EnemyThrowerThrow
 * WHAT IT DOES: Throws the missile that steers itself, 12 dots to the left of the enemy and 4 below, with a first speed by
 * the character's direction. With no free actor nothing is thrown.
 */
void EnemyThrowerThrow(Actor *a)
{
    const s16le *speed = &data.thrown_first_speeds[a->boss.hero_direction * 2];
    Actor *thrown = ActorMake(EnemyThrownUpdate, 0x2801);

    if (thrown == NULL)
        return;
    set_whole(&thrown->boss.place_x, (s16)(whole(a->boss.place_x) - 12));
    set_whole(&thrown->boss.place_y, (s16)(whole(a->boss.place_y) + 4));
    set_whole(&thrown->boss.speed_x, speed[0]);
    set_whole(&thrown->boss.speed_y, speed[1]);
    thrown->boss.nearest_hero = a->boss.nearest_hero;
    thrown->boss.owner = a;
}
