/* orbit_enemy.c: the boss with six parts that circle about it: its choice of moves and attacks, its flight, the parts. */
#include "actor/orbit_enemy.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/actor_move.h"
#include "actor/enemy_circler.h"
#include "data/data.h"
#include "plus/plus.h"

enum { NO_ATTACK_BEFORE = 0, ATTACK_BEFORE = 0xFFFF };     /* boss.mode: whether an attack has just been chosen */
enum { THIRD_FORM = 2 };                                    /* boss.variant */
enum { PARTS = 6, WIDEST = 80, WIDER_BY = 4, FRAMES_ROUND = 80 };
enum { PART_STARTS, PART_OUT, PART_ROUND, PART_IN };        /* a part's boss.state */

static const u8 *script_of(const u16le *links, int entry)
{
    return data_at(SET_ENEMY_SCRIPTS, links[entry]);
}

/*
 * @routine C2:62B8 EnemyOrbitStart
 * WHAT IT DOES: Start of the boss.
 */
void EnemyOrbitStart(Actor *a)
{
    a->boss.step = 1;
    a->boss.mode = NO_ATTACK_BEFORE;
}

/*
 * @routine C2:62C2 EnemyOrbitChooseMove
 * WHAT IT DOES: Picks the boss's next move.
 * HOW: Right after an attack one time in two, and otherwise one time in five, it goes after a character taken by chance.
 * Else it is the nearest one, and one of three scripts goes by the direction he is in. A "New Game +" can have it go after one seldom, or
 * never.
 */
const u8 *EnemyOrbitChooseMove(Actor *a)
{
    bool any_hero = false;

    if (a->boss.mode != NO_ATTACK_BEFORE) {
        a->boss.mode = NO_ATTACK_BEFORE;
        any_hero = ActorRandom(1) == 0;
    }
    if (!plus(PLUS_GIGAS_BOSSES_NEVER_DISASSEMBLE) && (plus(PLUS_GIGAS_BOSSES_DISASSEMBLE_LESS) ? ActorRandom(3) == 0
                                                                                              : any_hero || ActorRandom(4) == 0)) {
        a->boss.nearest_hero = (u16)ActorRandom(2);
        return script_of(data.orbit_scripts, ORBIT_ANY_HERO);
    }
    ActorLookAtNearestFour(a);
    if (a->boss.hero_direction % 2 != 0)
        return script_of(data.orbit_scripts, ORBIT_ACROSS_DOWN);
    return script_of(data.orbit_scripts, a->boss.hero_direction == 0 ? ORBIT_RIGHT : ORBIT_LEFT);
}

/* One of the third form's three by chance; one of them needs a character whom nothing ails, else there is no attack. */
static const u8 *attack_third(Actor *a)
{
    int pick = ActorRandom(2);

    if (data.orbit_attacks_third[pick] == data.orbit_scripts[ORBIT_NEEDS_WELL_HERO]
        && g.actors[a->boss.nearest_hero].condition != 0) {
        a->boss.mode = NO_ATTACK_BEFORE;
        return NULL;
    }
    return script_of(data.orbit_attacks_third, pick);
}

/*
 * @routine C2:630F EnemyOrbitChooseAttack
 * WHAT IT DOES: Picks the boss's next attack: one for a character near below it, one time in three another of its form,
 * else by chance from the form's own list.
 */
const u8 *EnemyOrbitChooseAttack(Actor *a)
{
    a->boss.mode = ATTACK_BEFORE;
    ActorLookAtNearestFour(a);
    if (a->boss.hero_direction == 1 && ActorNearnessOfHero(a, a->boss.nearest_hero) < 3)
        return script_of(data.orbit_near_attacks, a->boss.variant);
    if (ActorRandom(2) == 0)
        return script_of(data.orbit_special_attacks, a->boss.variant);
    if (a->boss.variant == THIRD_FORM)
        return attack_third(a);
    return script_of(a->boss.variant == 0 ? data.orbit_attacks_first : data.orbit_attacks_second, ActorRandom(1));
}

/*
 * @routine C2:63AC EnemyOrbitChase
 * WHAT IT DOES: Flies after the nearest character, gaining speed up to 4 dots a frame, and turns away from walls.
 */
void EnemyOrbitChase(Actor *a)
{
    ActorLookAtNearestEight(a);
    ActorSpeedUpTowards(a, 4, data.orbit_speed_gains);
    ActorMoveChoosing(a, true);
}

/*
 * @routine C2:63D4 EnemyOrbitMakeParts
 * WHAT IT DOES: Script order: sends out the six parts that circle about the boss, or as many as there are free actors.
 */
void EnemyOrbitMakeParts(Actor *a)
{
    for (int i = 0; i < PARTS; i++) {
        Actor *part = ActorMake(EnemyOrbitPartUpdate, 0xA901);
        EnemyCirclerOwn *own;

        if (part == NULL)
            break;
        own = circler_own(part);
        own->boss = a;
        own->middle_x = data.orbit_part_middles[i * 2];
        own->middle_y = data.orbit_part_middles[i * 2 + 1];
        own->angle_across = data.orbit_part_angles_x[i];
        own->angle_down = data.orbit_part_angles_y[i];
    }
}

/*
 * @routine C2:6483 EnemyOrbitPartIn
 * WHAT IT DOES: The part circles inward again; true when it has reached the middle.
 */
static bool part_in(Actor *part)
{
    EnemyCirclerOwn *own = circler_own(part);

    EnemyCirclerTurn(part);
    if (own->radius < WIDER_BY)
        return true;
    own->radius -= WIDER_BY;
    EnemyCirclerPlace(part);
    return false;
}

/*
 * @routine C2:646C EnemyOrbitPartRound
 * WHAT IT DOES: The part circles at its widest for 80 frames.
 */
static bool part_round(Actor *part)
{
    if (part->boss.frames < FRAMES_ROUND) {
        EnemyCirclerTurn(part);
        EnemyCirclerPlace(part);
        return false;
    }
    part->boss.state = PART_IN;
    return part_in(part);
}

/*
 * @routine C2:644B EnemyOrbitPartOut
 * WHAT IT DOES: The part circles outward. In the frame in which it is wide enough it goes round at once, and so turns
 * twice.
 */
static bool part_out(Actor *part)
{
    EnemyCirclerOwn *own = circler_own(part);

    EnemyCirclerTurn(part);
    if (own->radius + WIDER_BY < WIDEST) {
        own->radius += WIDER_BY;
        EnemyCirclerPlace(part);
        return false;
    }
    part->boss.state = PART_ROUND;
    part->boss.frames = 0;
    return part_round(part);
}

/*
 * @routine C2:6437 EnemyOrbitPartStart
 * WHAT IT DOES: Start of a circling part; the first step outward comes at once.
 */
static bool part_start(Actor *part)
{
    part->boss.state = PART_OUT;
    ActorSetAnimation(part, 0xC0);
    part->state = 1;
    part->effect_done = 0;
    circler_own(part)->radius = 1;
    return part_out(part);
}

/*
 * @routine C2:641D EnemyOrbitPartUpdate
 * WHAT IT DOES: One frame of a circling part: it starts, goes out, round, and in again. It goes at once if the boss is
 * beaten.
 */
bool EnemyOrbitPartUpdate(Actor *part)
{
    if (circler_own(part)->boss->condition & AILMENT_DEAD)
        return true;
    switch (part->boss.state) {
    case PART_STARTS:
        return part_start(part);
    case PART_OUT:
        return part_out(part);
    case PART_ROUND:
        return part_round(part);
    default:
        return part_in(part);
    }
}
