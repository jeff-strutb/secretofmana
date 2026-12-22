/* rooted_ball.c: the ball thrown by the boss that comes out of the ground: it bounces after a character and bursts. */
#include "actor/rooted_boss.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_companions.h"
#include "actor/actor_move.h"
#include "actor/actor_strikes.h"
#include "actor/color_sets.h"
#include "audio/orders.h"
#include "data/tables.h"

/* The states of the ball. */
enum { BALL_STARTS, BALL_CHASES, BALL_BURSTS };

enum {
    ANIMATION_BALL = 0x75, ANIMATION_BURST = 0x170,
    COLOUR_SET = 15, BURST_COLOURS = 0x48, BOSS_COLOURS = 0x22,
    FASTEST = 2,                        /* dots a frame */
    DOT = 0x10000
};

/* Gives the set of colours back to the boss: there are three lists for each variant. */
static void colours_of_boss(const Actor *boss)
{
    EffectColorsSet(BOSS_COLOURS + boss->boss.variant * 3, COLOUR_SET);
}

/*
 * @routine C2:507D EnemyBallBounce
 * WHAT IT DOES: Movement of the ball each frame: up and down, and across the ground.
 */
static void bounce(Actor *a)
{
    a->boss.altitude += a->boss.rise;
    if (a->boss.altitude < 0) {
        SoundPlayEffect(0x1C, true, 0);
        a->boss.rise = -a->boss.rise;
        a->boss.altitude = 0;
    }
    ActorMoveChoosing(a, true);
    a->boss.rise -= DOT;
}

/*
 * @routine C2:4F91 EnemyBallStart
 * WHAT IT DOES: First frame of the ball: 128 dots high, without speed along the ground, with its shadow.
 */
static void starts(Actor *a)
{
    a->boss.state = BALL_CHASES;
    set_whole(&a->boss.altitude, 128);
    a->state = 1;
    a->effect_done = 0;
    ActorSetAnimation(a, ANIMATION_BALL);
    a->boss.shadow_size = 0;
    a->boss.move_routine = bounce;
    a->boss.speed_x = 0;
    a->boss.speed_y = 0;
    a->boss.rise = 16 * DOT;
    ActorMakeShadow(a, 1);
    colours_of_boss(a->boss.owner);
}

/*
 * @routine C2:4FEB EnemyBallChase
 * WHAT IT DOES: Steers the bouncing ball after its character, and lets it burst when it is over him: less than 32 dots away and
 * less than 64 high.
 */
static void chases(Actor *a)
{
    int hero = a->boss.nearest_hero;

    if (ActorDistanceToHero(a, hero) >= 32 || whole(a->boss.altitude) >= 64) {
        a->boss.hero_direction = (u16)ActorHeroDirection8(a, hero);
        ActorSpeedUpTowards(a, FASTEST, data.rooted_ball_steering);
        return;
    }
    a->boss.state = BALL_BURSTS;
    a->boss.shadow_size = 0;
    a->boss.move_routine = NULL;
    set_whole(&a->boss.altitude, 0);
    rooted_ball_own(a)->has_hit = false;
    ActorSetAnimation(a, ANIMATION_BURST);
    EffectColorsSet(BURST_COLOURS, COLOUR_SET);
}

/*
 * @routine C2:5041 EnemyBallBurst
 * WHAT IT DOES: The burst hits a character once; when it is over the boss is told and the ball goes.
 * HOW: An original mistake: when the character touched was hit by this boss before, his number is taken for the ball in that
 * frame, and the end of the animation is read from low memory. For the boy it is found over and the burst ends at once; for
 * the other two it is not, so the burst stays at least as long as it touches them.
 */
static bool bursts(Actor *a)
{
    bool over = a->boss.animation_runs == 0;

    if (!rooted_ball_own(a)->has_hit) {
        switch (ActorOwnerHitsHero(a)) {
        case TOUCH_NONE:
            break;
        case TOUCH_NEW:
            rooted_ball_own(a)->has_hit = true;
            break;
        case TOUCH_NOTED:
            over = EnemyFindStruckHero(a) == 0;
            break;
        }
    }
    if (!over)
        return false;
    colours_of_boss(a->boss.owner);
    rooted_own(a->boss.owner)->ball_burst = true;
    return true;
}

/*
 * @routine C2:4F7D EnemyBallUpdate
 * WHAT IT DOES: Runs the thrown ball. It is drawn in the order of its place on the ground.
 */
bool EnemyBallUpdate(Actor *a)
{
    a->screen_y = whole(a->boss.place_y);
    switch (a->boss.state) {
    case BALL_STARTS:   starts(a); break;
    case BALL_CHASES:   chases(a); break;
    case BALL_BURSTS:   return bursts(a);
    }
    return false;
}
