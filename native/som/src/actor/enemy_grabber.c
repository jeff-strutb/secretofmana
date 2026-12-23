/* enemy_grabber.c: a boss that lifts a character off the ground: its start, its moves and attacks, the lift and its flight. */
#include "actor/enemy_grabber.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/actor_move.h"
#include "actor/boss_scripts.h"
#include "plus/plus.h"

/* boss.mode is set by the scripts: 0 near the ground, more once it has risen. */

/*
 * @routine C2:6B1B EnemyGrabberStart
 * WHAT IT DOES: Start of the boss: 64 dots high. All variants but the first go with the first layer, whatever they are made
 * with.
 */
void EnemyGrabberStart(Actor *a)
{
    set_whole(&a->boss.altitude, 64);
    if (a->boss.variant != 0)
        a->boss.look = (u16)((a->boss.look & ~LOOK_SCROLLS) | 1);
}

/*
 * @routine C2:6B33 EnemyGrabberChooseMove
 * WHAT IT DOES: Picks the boss's next move. Near the ground it rises one time in three, else it moves by the direction of the
 * nearest character; up in the air it is one of two scripts, the second, which ends the flight, one time in four, or in a
 * "New Game +" after a set number of deeds.
 */
const u8 *EnemyGrabberChooseMove(Actor *a)
{
    ActorLookAtNearestFour(a);
    if (a->boss.mode != 0 && plus(PLUS_VAMPIRE_FORM_CHANGE))
        return boss_script(data.grabber_scripts, --a->boss.mode != 0 ? GRABBER_HIGH : GRABBER_HIGH_SELDOM);
    if (a->boss.mode != 0)
        return boss_script(data.grabber_scripts, ActorRandom(3) != 0 ? GRABBER_HIGH : GRABBER_HIGH_SELDOM);
    if (ActorRandom(2) == 0)
        return boss_script(data.grabber_scripts, GRABBER_RISE);
    return boss_script_by_direction(data.grabber_moves, a);
}

/*
 * @routine C2:6B63 EnemyGrabberChooseAttack
 * WHAT IT DOES: Picks the boss's next attack. Near the ground it is, for a character within four steps who is not above it,
 * the script for his direction, else always the same one; up in the air one of three by chance for the first variant,
 * one of six for the other.
 */
const u8 *EnemyGrabberChooseAttack(Actor *a)
{
    enum { UP = 3 };            /* of four directions */

    ActorLookAtNearestFour(a);
    if (a->boss.mode != 0) {
        if (a->boss.variant != 0)
            return boss_script_by_chance(data.grabber_attacks_other, 6);
        return boss_script_by_chance(data.grabber_attacks_first, 3);
    }
    if (ActorDistanceSteps(a, a->boss.nearest_hero) < 4 && a->boss.hero_direction != UP)
        return boss_script_by_direction(data.grabber_attacks_near, a);
    return boss_script(data.grabber_scripts, GRABBER_DIVE);
}

/*
 * @routine C2:6BAE EnemyGrabberShoot
 * WHAT IT DOES: Sends out a shot that follows the character the boss is after. It starts 32 dots above the boss's place with
 * a speed by the character's direction, of four, looked up among those for eight. With no actor free there is no shot.
 */
void EnemyGrabberShoot(Actor *a)
{
    const s16le *speed = &data.grabber_shot_steering[a->boss.hero_direction * 2];
    Actor *shot = ActorMake(EnemyGrabberShotUpdate, 0xA901);

    if (shot == NULL)
        return;
    set_whole(&shot->boss.place_x, whole(a->boss.place_x));
    set_whole(&shot->boss.place_y, (s16)(whole(a->boss.place_y) - 32));
    set_whole(&shot->boss.speed_x, speed[0]);
    set_whole(&shot->boss.speed_y, speed[1]);
    shot->boss.nearest_hero = a->boss.nearest_hero;
    shot->boss.owner = a;
}

/*
 * @routine C2:6BFF EnemyGrabberMakePuff
 * WHAT IT DOES: Makes a short picture where the boss is, at the boss's height.
 * HOW: Shots that have not hit yet can have taken all actors. The original did not look at that and wrote place, height and
 * owner over variables of the map. What is left of it to see is that the map's second layer counts as not there from then
 * on and no longer scrolls. The others are the object of an event, for which the event at the end of this fight does not
 * ask; the hero the others go by, who is set again in the next frame, after the heroes' step; and the length of a row of the
 * second layer, wrong for one that comes into the picture in that very frame, which has no counterpart here.
 */
void EnemyGrabberMakePuff(Actor *a)
{
    Actor *puff = ActorMake(EnemyGrabberPuffUpdate, (u16)((a->boss.look & LOOK_SCROLLS) | 0xA920));

    if (puff == NULL) {
        g.layer_2_scrolls = 0;
        return;
    }
    set_whole(&puff->boss.place_x, whole(a->boss.place_x));
    set_whole(&puff->boss.place_y, whole(a->boss.place_y));
    set_whole(&puff->boss.altitude, whole(a->boss.altitude));
    puff->boss.owner = a;
}

/*
 * @routine C2:6C35 EnemyGrabberLift
 * WHAT IT DOES: Takes hold of the character the boss is after and carries him along, 24 dots off the ground and one dot
 * lower on the map than the boss. Not one who is under a spell or has one of the ailments that change what he is.
 */
void EnemyGrabberLift(Actor *a)
{
    enum {
        NOT_TO_LIFT = AILMENT_DEAD | AILMENT_ON_FIRE | AILMENT_BARREL | AILMENT_BALLOON | AILMENT_PETRIFIED | AILMENT_FROZEN
                      | AILMENT_SLOWED,
        ACT_HELD = 0x19, HELD_TIME = 32
    };
    Actor *hero = boss_target(a);

    if ((hero->condition & NOT_TO_LIFT) || hero->effect != EFFECT_NONE)
        return;
    hero->act = ACT_HELD;
    hero->condition |= AILMENT_FLINCHES;
    hero->ailment_timers[TIMER_DOWN] = HELD_TIME;
    hero->lift = 24;
    hero->x = whole(a->boss.place_x);
    hero->y = (s16)(whole(a->boss.place_y) + 1);
}

/*
 * @routine C2:6C77 EnemyGrabberDrop
 * WHAT IT DOES: Lets the character go again, two dots lower.
 */
void EnemyGrabberDrop(Actor *a)
{
    enum { ACT_DROPPED = 0x0E };
    Actor *hero = boss_target(a);

    hero->y = (s16)(hero->y + 2);
    if (hero->effect == EFFECT_NONE)
        hero->act = ACT_DROPPED;
    hero->ailment_timers[TIMER_DOWN] = 1;
}

/*
 * @routine C2:6CCB EnemyGrabberRise
 * WHAT IT DOES: Moves the boss for one frame, with a change of height in whole dots.
 */
void EnemyGrabberRise(Actor *a)
{
    set_whole(&a->boss.altitude, (s16)(whole(a->boss.altitude) + whole(a->boss.rise)));
    ActorMoveWhole(a);
}

/*
 * @routine C2:6CD9 EnemyGrabberIsHigh
 * WHAT IT DOES: Tells whether the boss is 96 dots up or more. The height is compared without its sign, as in the original.
 */
bool EnemyGrabberIsHigh(Actor *a)
{
    return (u16)whole(a->boss.altitude) >= 96;
}

/*
 * @routine C2:6CE0 EnemyGrabberChase
 * WHAT IT DOES: One frame of flight in which the boss is pulled towards the character it is after.
 */
void EnemyGrabberChase(Actor *a)
{
    int direction = ActorHeroDirection4(a, a->boss.nearest_hero);
    const s32le *pull = data.grabber_pulls[direction];

    a->boss.hero_direction = (u16)direction;
    a->boss.speed_x += pull[0];
    a->boss.speed_y += pull[1];
    ActorMoveWhole(a);
}

/*
 * @routine C2:6D2F EnemyGrabberFlyByHero
 * WHAT IT DOES: One frame of flight at two dots a frame, in a direction that goes by where the character is.
 */
void EnemyGrabberFlyByHero(Actor *a)
{
    const s16le *speed = &data.grabber_speeds[ActorHeroDirection8(a, a->boss.nearest_hero) * 2];

    set_whole(&a->boss.speed_x, speed[0]);
    set_whole(&a->boss.speed_y, speed[1]);
    ActorMoveWhole(a);
}
