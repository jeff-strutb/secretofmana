/* faller_enemy.c: the boss that comes down from above: its start, its choice of moves and attacks, its flight. */
#include "actor/faller_enemy.h"

#include "actor/actor_aim.h"
#include "actor/actor_colours.h"
#include "actor/actor_defeat.h"
#include "actor/actor_math.h"
#include "actor/actor_move.h"
#include "actor/color_sets.h"
#include "actor/enemy_script.h"
#include "data/data.h"

enum { NEAR_STEPS = 3, SECOND_FORM = 1 };

/* boss.struck_marks: bits 5 and 6 keep it from attacking once more; it clears them with the two beside them */
enum { MARKS_AGAINST_AGAIN = 0x60, MARKS_CLEARED = 0xF0 };

static const u8 *script_of(const u16le *links, int entry)
{
    return data_at(SET_ENEMY_SCRIPTS, links[entry]);
}

/*
 * @routine C2:53F1 EnemyFallerStartMarked
 * @routine C2:53F4 EnemyFallerStart
 * WHAT IT DOES: Start of the boss: puts it high up, with nothing done yet.
 * HOW: The first of the two, only in the US version, just named the bank of its pictures.
 */
void EnemyFallerStart(Actor *a)
{
    a->boss.mode = 0;
    faller_own(a)->great_attack_done = false;
    set_whole(&a->boss.altitude, 1024);
    a->boss.shadow_size = 5;
}

/*
 * @routine C2:540C EnemyFallerChooseMove
 * WHAT IT DOES: Picks the boss's next move by the nearest character's distance and direction.
 */
const u8 *EnemyFallerChooseMove(Actor *a)
{
    bool near;

    ActorLookAtNearestFour(a);
    near = ActorDistanceSteps(a, a->boss.nearest_hero) < NEAR_STEPS;
    return script_of(near ? data.faller_near_moves : data.faller_far_moves, a->boss.hero_direction);
}

/* True when the character is near, and to the right, below or up to the right of the boss. */
static bool hero_in_reach(const Actor *a)
{
    int direction;

    if (ActorDistanceSteps(a, a->boss.nearest_hero) >= NEAR_STEPS)
        return false;
    direction = ActorHeroDirection8(a, a->boss.nearest_hero);
    return direction < 3 || direction >= 7;
}

/* What one of its two forms attacks with. */
typedef struct Attacks {
    const u16le *seldom, *usual;            /* two scripts each */
    const u16le *again;                     /* three */
    int last;                               /* FALLER_ script */
} Attacks;

/* While boss.mode is 0: one time in four a seldom attack, else the close one if the character is well placed, else a
   usual one. Its scripts set the mode: then two times in three one more attack, as long as nothing in boss.struck_marks
   is against it, else the last one. */
static const u8 *choose_attack(Actor *a, Attacks attacks)
{
    if (a->boss.mode == 0) {
        if (ActorRandom(3) == 0) {
            a->boss.struck_marks &= (u8)~MARKS_CLEARED;
            return script_of(attacks.seldom, ActorRandom(1));
        }
        if (hero_in_reach(a))
            return script_of(data.faller_scripts, FALLER_CLOSE);
        return script_of(attacks.usual, ActorRandom(1));
    }
    if (ActorRandom(2) != 0 && !(a->boss.struck_marks & MARKS_AGAINST_AGAIN))
        return script_of(attacks.again, ActorRandom(2));
    a->boss.struck_marks &= (u8)~MARKS_CLEARED;
    return script_of(data.faller_scripts, attacks.last);
}

/*
 * @routine C2:543D EnemyFallerAttackFirst
 * WHAT IT DOES: The first form's choice of attack.
 */
static const u8 *attack_first(Actor *a)
{
    return choose_attack(a, (Attacks){ data.faller_seldom_attacks, data.faller_usual_attacks, data.faller_second_attacks,
                                       FALLER_LAST });
}

/*
 * @routine C2:54C7 EnemyFallerAttackSecond
 * WHAT IT DOES: The second form's choice of attack: once, when it is badly hurt, its great attack; else as the first
 * form, with scripts of its own.
 */
static const u8 *attack_second(Actor *a)
{
    if (!faller_own(a)->great_attack_done && ActorOwnLoss(a) >= 3) {
        faller_own(a)->great_attack_done = true;
        return script_of(data.faller_scripts, FALLER_GREAT);
    }
    return choose_attack(a, (Attacks){ data.faller_form2_seldom_attacks, data.faller_form2_usual_attacks,
                                       data.faller_form2_second_attacks, FALLER_FORM2_LAST });
}

/*
 * @routine C2:542E EnemyFallerChooseAttack
 * WHAT IT DOES: Picks the boss's next attack: turns to the nearest character, and then as its form does.
 */
const u8 *EnemyFallerChooseAttack(Actor *a)
{
    ActorLookAtNearestFour(a);
    return a->boss.variant == SECOND_FORM ? attack_second(a) : attack_first(a);
}

/*
 * @routine C2:556D EnemyFallerHurtScript
 * WHAT IT DOES: Names the script to go on with when the boss is struck.
 */
const u8 *EnemyFallerHurtScript(Actor *a)
{
    (void)a;
    return script_of(data.faller_scripts, FALLER_STRUCK);
}

/*
 * @routine C2:5572 EnemyFallerDie
 * WHAT IT DOES: Script order: starts the common end of a boss.
 */
void EnemyFallerDie(Actor *a)
{
    EnemyDefeatFlash(a);
}

/*
 * @routine C2:5576 EnemyFallerDeathFlash
 * WHAT IT DOES: A frame of the boss's end: a blast every fourth frame, and its colours turn.
 */
void EnemyFallerDeathFlash(Actor *a)
{
    if (a->boss.frames % 4 == 0)
        EnemyDefeatMakeFlash(a);
    ActorTurnRowColours(a);
}

/*
 * @routine C2:5586 EnemyFallerWake
 * WHAT IT DOES: Script order: ends the effect the boss is under and puts its colours right.
 */
void EnemyFallerWake(Actor *a)
{
    enum { ITS_COLOURS = 0x2F };

    a->effect = EFFECT_NONE;
    a->missiles_fly = false;
    ActorAskForMessage(0x8A, 0);
    EffectColorsSet(ITS_COLOURS, 13);
    EffectColorsSet(ITS_COLOURS, 14);
}

/*
 * @routine C2:55A2 EnemyFallerCatch
 * WHAT IT DOES: Catches the character the boss is after, if he can be caught, and draws him to it: 16 dots right of the
 * boss and one in front of it.
 */
void EnemyFallerCatch(Actor *a)
{
    enum {
        CANNOT_BE_CAUGHT = AILMENT_SLOWED | AILMENT_FROZEN | AILMENT_PETRIFIED | AILMENT_BALLOON | AILMENT_BARREL
                         | AILMENT_ON_FIRE | AILMENT_DEAD
    };
    Actor *hero = &g.actors[a->boss.nearest_hero];

    if ((hero->condition & CANNOT_BE_CAUGHT) || hero->effect != EFFECT_NONE)
        return;
    hero->act = 0x07;
    hero->condition |= AILMENT_FLINCHES;
    hero->ailment_timers[TIMER_DOWN] = 32;
    hero->x = (s16)(whole(a->boss.place_x) + 16);
    hero->y = (s16)(whole(a->boss.place_y) + 1);
}

/*
 * @routine C2:55E3 EnemyFallerThrow
 * WHAT IT DOES: Lets go of the character the boss had caught: he comes two dots forward and falls.
 */
void EnemyFallerThrow(Actor *a)
{
    Actor *hero = &g.actors[a->boss.nearest_hero];

    hero->y = (s16)(hero->y + 2);
    if (hero->effect == EFFECT_NONE)
        hero->act = 0x0E;
    hero->ailment_timers[TIMER_DOWN] = 1;
}

/*
 * @routine C2:560B EnemyFallerAim
 * WHAT IT DOES: Script order: sets its speed straight at the character, 12 dots a frame.
 */
void EnemyFallerAim(Actor *a)
{
    ActorSpeedStraightAtHero(a, 12);
}

/* One axis of the bounce: goes on, and if that is barred goes back and turns the speed about. */
static void bounce_along(Actor *a, s32 *place, s32 *speed)
{
    set_whole(place, (s16)(whole(*place) + whole(*speed)));
    if (ActorTouchesWall(a) || ActorTouchesHero(a)) {
        set_whole(place, (s16)(whole(*place) - whole(*speed)));
        set_whole(speed, (s16)-whole(*speed));
    }
}

/*
 * @routine C2:5612 EnemyFallerBounce
 * WHAT IT DOES: Its movement in each frame of a straight flight that bounces off walls and characters: across first, then
 * down.
 */
void EnemyFallerBounce(Actor *a)
{
    bounce_along(a, &a->boss.place_x, &a->boss.speed_x);
    bounce_along(a, &a->boss.place_y, &a->boss.speed_y);
}

/*
 * @routine C2:5663 EnemyFallerChase
 * WHAT IT DOES: Its movement in each frame: straight after the character, one of 8 ways, two dots a frame.
 */
void EnemyFallerChase(Actor *a)
{
    const Actor *hero = &g.actors[a->boss.nearest_hero];
    int direction = ActorDirectionOf8(whole(a->boss.place_x), whole(a->boss.place_y), hero->x, hero->y);

    set_whole(&a->boss.speed_x, data.faller_chase_speeds[direction * 2]);
    set_whole(&a->boss.speed_y, data.faller_chase_speeds[direction * 2 + 1]);
    ActorMoveWhole(a);
}

/*
 * @routine C2:56C3 EnemyFallerLanded
 * WHAT IT DOES: Tells whether the boss is down, 32 dots high or less, and if so puts it on the ground.
 */
bool EnemyFallerLanded(Actor *a)
{
    if (whole(a->boss.altitude) > 32)
        return false;
    a->boss.altitude = 0;
    a->boss.move_routine = NULL;
    return true;
}
