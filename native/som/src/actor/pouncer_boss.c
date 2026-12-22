/* pouncer_boss.c: the boss that leaps up and comes down on a character: its start, its moves and attacks, its leap. */
#include "actor/pouncer_boss.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/actor_move.h"
#include "actor/catcher_enemy.h"
#include "actor/side_parts.h"
#include "data/data.h"
#include "menu/actor_values.h"

/* boss.mode: its low byte is the mode, 0 or 1, which its scripts set */
enum {
    MODE_NUMBER = 0x00FF,
    FIRST_ATTACK_MADE = 0x8000              /* the second mode's first attack was made; it counts in the first mode too */
};

static const u8 *script_of(const u16le *links, int entry)
{
    return data_at(SET_ENEMY_SCRIPTS, links[entry]);
}

/* Makes one of its two loose parts. Without a free actor there is none; the original then wrote into variables of the
   layers' scrolling that are worked out anew in the same frame. */
static void make_part(Actor *a, bool second)
{
    Actor *part = ActorMake(EnemySidePartUpdate, 0x3801);

    if (part == NULL)
        return;
    part->boss.owner = a;
    side_part_own(part)->second = second;
}

/*
 * @routine C2:5150 EnemyPouncerStartMarked
 * @routine C2:5153 EnemyPouncerStart
 * WHAT IT DOES: Start of the boss: its size, its attack values and its two loose parts.
 * HOW: The first of the two, only in the US version, just named the bank of its pictures.
 */
void EnemyPouncerStart(Actor *a)
{
    a->boss.feet = 42;
    a->boss.body_size = 17;
    StatusActorSetWeapon(a, 0x5F);
    make_part(a, false);
    make_part(a, true);
}

/*
 * @routine C2:51A2 EnemyPouncerMoveFirst
 * WHAT IT DOES: The move in the first mode: the plain one after the second mode's first attack, and one time in three
 * before; else one for the direction of the nearest character.
 */
static const u8 *move_first(Actor *a)
{
    ActorLookAtNearestFour(a);
    if ((a->boss.mode & FIRST_ATTACK_MADE) || ActorRandom(2) == 0)
        return script_of(data.pouncer_scripts, POUNCER_PLAIN);
    return script_of(data.pouncer_moves, a->boss.hero_direction);
}

/*
 * @routine C2:5193 EnemyPouncerChooseMove
 * @routine C2:51C9 EnemyPouncerMoveSecond
 * WHAT IT DOES: Picks the boss's next move; in the second mode it is always the same.
 */
const u8 *EnemyPouncerChooseMove(Actor *a)
{
    if ((a->boss.mode & MODE_NUMBER) == 0)
        return move_first(a);
    return script_of(data.pouncer_scripts, POUNCER_SECOND_MOVE);
}

/*
 * @routine C2:51DC EnemyPouncerAttackFirst
 * WHAT IT DOES: The attack in the first mode, by where the nearest character is, whether the boss has a wall against
 * spells, and whether the character is well.
 * HOW: The random number is drawn for one who is not well too, though it decides nothing.
 */
static const u8 *attack_first(Actor *a)
{
    int pick;

    ActorLookAtNearestFour(a);
    if ((a->boss.mode & FIRST_ATTACK_MADE) && a->boss.hero_direction == 1
        && ActorDistanceSteps(a, a->boss.nearest_hero) < 2)
        return script_of(data.pouncer_scripts, POUNCER_CLOSE);
    if (ActorHeroDirection8(a, a->boss.nearest_hero) >= 4)
        return script_of(data.pouncer_scripts, POUNCER_FROM_BELOW);
    if (!(a->shields & SHIELD_SPELL_WALL))
        return script_of(data.pouncer_scripts, POUNCER_NO_WALL);
    pick = ActorRandom(1);
    if (g.actors[a->boss.nearest_hero].condition != 0)
        return script_of(data.pouncer_scripts, POUNCER_PLAIN);
    return script_of(data.pouncer_attacks, pick);
}

/*
 * @routine C2:5248 EnemyPouncerAttackSecond
 * WHAT IT DOES: The attack in the second mode: the first time one of four by chance, from then on always the same.
 */
static const u8 *attack_second(Actor *a)
{
    if (a->boss.mode & FIRST_ATTACK_MADE)
        return script_of(data.pouncer_scripts, POUNCER_SECOND_ATTACK);
    a->boss.mode |= FIRST_ATTACK_MADE;
    return script_of(data.pouncer_first_attacks, ActorRandom(3));
}

/*
 * @routine C2:51CD EnemyPouncerChooseAttack
 * WHAT IT DOES: Picks the boss's next attack by its mode. There always is one.
 */
const u8 *EnemyPouncerChooseAttack(Actor *a)
{
    return (a->boss.mode & MODE_NUMBER) == 0 ? attack_first(a) : attack_second(a);
}

/*
 * @routine C2:526A EnemyPouncerHitScript
 * WHAT IT DOES: Names the script that runs when the boss was struck, one for each mode.
 */
const u8 *EnemyPouncerHitScript(Actor *a)
{
    return script_of(data.pouncer_hit_scripts, a->boss.mode & MODE_NUMBER);
}

/*
 * @routine C2:5278 EnemyPouncerLeap
 * WHAT IT DOES: Its movement in each frame of a leap: up and down, and across the ground. It comes to rest on the ground,
 * though the pull goes on from there.
 */
void EnemyPouncerLeap(Actor *a)
{
    a->boss.altitude = (s32)((u32)a->boss.altitude + (u32)a->boss.rise);
    if (a->boss.altitude < 0) {
        a->boss.altitude = 0;
        a->boss.rise = 0;
    }
    a->boss.rise = (s32)((u32)a->boss.rise + (u32)g.leap_pull);
    ActorMoveFine(a);
}

/*
 * @routine C2:52B0 EnemyPouncerOutOfSight
 * WHAT IT DOES: Tells the script whether the boss is high enough to be out of sight.
 */
bool EnemyPouncerOutOfSight(Actor *a)
{
    return (u16)whole(a->boss.altitude) >= 512;
}

/*
 * @routine C2:52B7 EnemyPouncerPin
 * WHAT IT DOES: Puts the character the boss is after under it, and holds him if nothing ails him and he is not under an
 * effect.
 */
void EnemyPouncerPin(Actor *a)
{
    Actor *hero = &g.actors[a->boss.nearest_hero];

    EnemyCatcherHideHeld(a);
    hero->x = whole(a->boss.place_x);
    hero->y = whole(a->boss.place_y);
    if (hero->condition != 0 || hero->effect != EFFECT_NONE || hero->look_flags != 0)
        return;
    hero->act = 0x24;
    hero->condition |= AILMENT_FLINCHES;
    hero->ailment_timers[TIMER_DOWN] = 32;
}

/*
 * @routine C2:52F0 EnemyPouncerMarkBothHit
 * WHAT IT DOES: Notes that the boss and the character it is after have struck each other already, so that neither strikes
 * the other while he is under it.
 */
void EnemyPouncerMarkBothHit(Actor *a)
{
    a->hit_by |= data.bit_of_number[a->boss.nearest_hero];
    g.actors[a->boss.nearest_hero].has_hit |= data.bit_of_number[actor_number(a) - HEROES];
}
