/* rider_boss.c: the boss with a loose part that rides on it: its start, its choice of moves and attacks. */
#include "actor/rider_boss.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/enemy_two_part.h"
#include "actor/nearest_slip.h"
#include "data/data.h"

enum { FAR_STEPS = 4, WAYS = 4 };

static const u8 *script_of(const u16le *links, int entry)
{
    return data_at(SET_ENEMY_SCRIPTS, links[entry]);
}

/*
 * @routine C2:4143 EnemyRiderPartFollow
 * WHAT IT DOES: Keeps the loose part on its boss, a little higher on the screen.
 */
void EnemyRiderPartFollow(Actor *part)
{
    const Actor *boss = part->boss.owner;

    set_whole(&part->boss.place_x, whole(boss->boss.place_x));
    set_whole(&part->boss.place_y, whole(boss->boss.place_y));
    part->screen_y = (s16)(boss->screen_y - 8);
}

/*
 * @routine C2:41F8 EnemyRiderStartMarked
 * @routine C2:41FB EnemyRiderStart
 * WHAT IT DOES: Start of the boss: 16 dots high, calm, and its loose part is made.
 * HOW: The first of the two, only in the US version, just named the bank of its pictures. Without a free actor the
 * boss has no part; the original then wrote the owner over a scroll value of the second layer, which is worked out
 * anew in the same frame.
 */
void EnemyRiderStart(Actor *a)
{
    Actor *part;

    set_whole(&a->boss.altitude, 16);
    a->boss.mode = 0;
    part = ActorMake(EnemySecondPartUpdate, 0x3801);
    if (part != NULL)
        part->boss.owner = a;
}

/*
 * @routine C2:4213 EnemyRiderChooseMove
 * WHAT IT DOES: Picks the boss's next move by the direction of the nearest character. While it is calm it looks whether
 * half its hit points are gone, which makes it angry.
 */
const u8 *EnemyRiderChooseMove(Actor *a)
{
    int nearest = ActorFindNearestHero(a);

    boss_notes_nearest(a, nearest);
    a->boss.hero_direction = (u16)ActorHeroDirection4(a, nearest);
    if (a->boss.mode == 0)
        EnemyTwoPartGetAngry(a);
    return script_of(data.rider_moves, a->boss.hero_direction + (a->boss.mode != 0 ? WAYS : 0));
}

/* What it attacks with in one of its two moods. */
typedef struct Attacks {
    int far, any_side;                      /* RIDER_ scripts */
    const u16le *first, *second;            /* by the character's direction */
} Attacks;

/* From afar it attacks one time in 256, nearer always, with one of three attacks by chance. */
static const u8 *attack_from(Actor *a, Attacks attacks)
{
    ActorLookAtNearestFour(a);
    if (ActorDistanceSteps(a, a->boss.nearest_hero) >= FAR_STEPS)
        return ActorRandom(0) != 0 ? NULL : script_of(data.rider_scripts, attacks.far);
    switch (ActorRandom(2)) {
    case 0:
        return script_of(attacks.first, a->boss.hero_direction);
    case 1:
        return script_of(attacks.second, a->boss.hero_direction);
    default:
        return script_of(data.rider_scripts, attacks.any_side);
    }
}

/*
 * @routine C2:4235 EnemyRiderChooseAttack
 * WHAT IT DOES: Picks the boss's next attack; the angry one has its own.
 */
const u8 *EnemyRiderChooseAttack(Actor *a)
{
    if (a->boss.mode == 0 && !EnemyTwoPartGetAngry(a))
        return attack_from(a, (Attacks){ RIDER_FAR, RIDER_ANY_SIDE, data.rider_attacks_a, data.rider_attacks_b });
    return attack_from(a, (Attacks){ RIDER_ANGRY_FAR, RIDER_ANGRY_ANY_SIDE, data.rider_attacks_c, data.rider_attacks_d });
}

/*
 * @routine C2:42D3 EnemyRiderHitScript
 * WHAT IT DOES: Names the script that runs when the boss was struck.
 */
const u8 *EnemyRiderHitScript(Actor *a)
{
    return script_of(data.rider_scripts, a->boss.mode == 0 ? RIDER_STRUCK : RIDER_ANGRY_STRUCK);
}
