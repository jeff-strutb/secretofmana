/* enemy_leaper.c: a boss that leaps between fixed places of its room: its start, its choice of moves, and the leap. */
#include "actor/enemy_leaper.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/actor_move.h"
#include "actor/boss_scripts.h"
#include "sprite/script_run.h"

/* boss.mode says which place the boss is on or leaps to: 0 at home, AT_OUTER and up one of the six outer places, AT_FRONT and
   up one of the two in front. The low four bits are the place's number. */
enum { AT_HOME = 0x00, AT_OUTER = 0x10, AT_FRONT = 0x20, PLACE_NUMBER = 0x0F };
enum { FLOATS_AT = 128, LEAP_FRAMES = 60 };

/*
 * @routine C2:66A0 EnemyLeaperStartMarked
 * @routine C2:66A3 EnemyLeaperStart
 * WHAT IT DOES: Start of the leaping boss: its height, the home place, and the two parts at its sides. From now on orders
 * for the picture as a whole are not carried out, so that the screen does not shake at this boss's end.
 * HOW: The first of the two, only in the US version, just named the bank of its pictures. For the parts actors are always
 * free: the boss has its map to itself.
 */
void EnemyLeaperStart(Actor *a)
{
    set_whole(&a->boss.altitude, FLOATS_AT);
    a->boss.mode = AT_HOME;
    for (int side = 0; side < 2; side++) {
        Actor *part = ActorMake(EnemyLeaperSideUpdate, 0x3821);

        part->boss.owner = a;
        /* no picture seen yet: the original finds the 0 that every record holds when a map starts */
        *leaper_side_own(part) = (EnemyLeaperSideOwn){ .side = (u8)side, .picture_seen = 0 };
    }
    g.actor_messages_off = true;
}

/*
 * @routine C2:66D9 EnemyLeaperChooseMove
 * @routine C2:66EB EnemyLeaperMoveFromHome
 * @routine C2:6713 EnemyLeaperMoveFromOuter
 * @routine C2:673D EnemyLeaperMoveFromFront
 * WHAT IT DOES: Picks the boss's next move: half the time by the direction of the nearest character; else from the home place
 * one of six by chance, from an outer place the one that belongs to it, and from the two in front always the same.
 */
const u8 *EnemyLeaperChooseMove(Actor *a)
{
    ActorLookAtNearestEight(a);
    if (ActorRandom(1) == 0)
        return boss_script_by_direction(data.leaper_moves, a);
    if (a->boss.mode < AT_OUTER)
        return boss_script_by_chance(data.leaper_home_moves, 6);
    if (a->boss.mode < AT_FRONT)
        return boss_script(data.leaper_outer_moves, a->boss.mode & PLACE_NUMBER);
    return boss_script(data.leaper_scripts, LEAPER_FROM_FRONT);
}

/*
 * @routine C2:675A EnemyLeaperChooseAttack
 * @routine C2:6769 EnemyLeaperAttackFirst
 * @routine C2:679E EnemyLeaperAttackSecond
 * WHAT IT DOES: Picks the boss's next attack: the first variant's is one time in three, if nothing at all ails the character,
 * one of two scripts, otherwise one of four; the second variant's is one of seven.
 */
const u8 *EnemyLeaperChooseAttack(Actor *a)
{
    ActorLookAtNearestEight(a);
    if (a->boss.variant != 0)
        return boss_script_by_chance(data.leaper_attacks_second, 7);
    if (ActorRandom(2) == 0 && boss_target(a)->condition == 0)
        return boss_script_by_chance(data.leaper_attacks_well, 2);
    return boss_script_by_chance(data.leaper_attacks, 4);
}

/*
 * @routine C2:67AE EnemyLeaperTurnColours
 * WHAT IT DOES: Moves five colours of the sprites' seventh set round by one place.
 */
void EnemyLeaperTurnColours(Actor *a)
{
    enum { FIRST = 6 * 16 + 7, COLOURS = 5 };
    u16 *colours = &g.sprite_palettes[FIRST];
    u16 first = colours[0];

    (void)a;
    for (int i = 0; i < COLOURS - 1; i++)
        colours[i] = colours[i + 1];
    colours[COLOURS - 1] = first;
}

/* The place in boss.mode, across and down. Each variant has a room of its own. */
static const u16le *place_to_be(const Actor *a)
{
    bool first = a->boss.variant == 0;
    int entry = (a->boss.mode & PLACE_NUMBER) * 2;

    if (a->boss.mode == AT_HOME)
        return first ? data.leaper_home_first : data.leaper_home_second;
    if (a->boss.mode & AT_FRONT)
        return &(first ? data.leaper_front_first : data.leaper_front_second)[entry];
    return &(first ? data.leaper_outer_first : data.leaper_outer_second)[entry];
}

/*
 * @routine C2:6877 EnemyLeaperSetSpeeds
 * WHAT IT DOES: Works out the speeds of a leap that takes 60 frames. The upward one is 30 times the size of the pull, so that
 * the boss is back at its height after them.
 */
static void EnemyLeaperSetSpeeds(Actor *a, AimVector way)
{
    s32 speed = (s32)(((u32)way.length << 16) / LEAP_FRAMES);
    u32 pull = g.leap_pull < 0 ? -(u32)g.leap_pull : (u32)g.leap_pull;
    uint64_t rise = (uint64_t)pull * (LEAP_FRAMES / 2);

    a->boss.speed_x = fixed_times(speed, way.step_x);
    a->boss.speed_y = fixed_times(speed, way.step_y);
    a->boss.rise = (s32)(u32)rise;
    walk_on_mark_long(rise);
}

/*
 * @routine C2:67D1 EnemyLeaperLeap
 * @routine C2:67E5 EnemyLeaperAim
 * @routine C2:67F1 EnemyLeaperAimFirst
 * @routine C2:6834 EnemyLeaperAimSecond
 * WHAT IT DOES: Starts a leap to the place in boss.mode.
 */
void EnemyLeaperLeap(Actor *a)
{
    const u16le *to = place_to_be(a);

    EnemyLeaperSetSpeeds(a, ActorAimVector(whole(a->boss.place_x), whole(a->boss.place_y), to[0], to[1]));
}

/*
 * @routine C2:68FB EnemyLeaperStand
 * @routine C2:6907 EnemyLeaperStandFirst
 * @routine C2:6960 EnemyLeaperStandSecond
 * WHAT IT DOES: Puts the boss exactly on the place it is to be on.
 */
void EnemyLeaperStand(Actor *a)
{
    const u16le *place = place_to_be(a);

    set_whole(&a->boss.place_x, (s16)place[0]);
    set_whole(&a->boss.place_y, (s16)place[1]);
}

/*
 * @routine C2:69B9 EnemyLeaperFly
 * WHAT IT DOES: One frame of the leap: the height, which never comes below 128, the pull downwards, and the way over the
 * ground.
 * HOW: The pull is added to the speed also in the frame of the landing. The height is compared without its sign, so one
 * below the ground would not be put back; from 128 a fall of more than that in one frame would be needed.
 */
void EnemyLeaperFly(Actor *a)
{
    a->boss.altitude = (s32)((u32)a->boss.altitude + (u32)a->boss.rise);
    if ((u16)whole(a->boss.altitude) < FLOATS_AT) {
        a->boss.altitude = (s32)FLOATS_AT << 16;
        a->boss.rise = 0;
    }
    a->boss.rise = (s32)((u32)a->boss.rise + (u32)g.leap_pull);
    ActorMoveFine(a);
}

/*
 * @routine C2:69F7 EnemyLeaperLanded
 * WHAT IT DOES: Ends the leap once the boss is down at its height again; true then.
 */
bool EnemyLeaperLanded(Actor *a)
{
    if (whole(a->boss.altitude) > FLOATS_AT)
        return false;
    a->boss.move_routine = NULL;
    a->boss.altitude = (s32)FLOATS_AT << 16;
    return true;
}
