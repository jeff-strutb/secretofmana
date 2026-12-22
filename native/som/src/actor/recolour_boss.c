/* recolour_boss.c: the boss that changes its colours: its choice of moves and attacks, and the changes. */
#include "actor/recolour_boss.h"

#include "actor/actor_aim.h"
#include "actor/actor_move.h"
#include "actor/boss_scripts.h"
#include "actor/color_sets.h"

/* boss.mode; also what the second one adds to the place in a row of scripts, counted in bytes there */
enum { FIRST_MODE = 0, SECOND_MODE = 8 };

/* The colours of its two sets. */
enum { SET_FIRST = 13, SET_SECOND = 14 };

/* Turns to the nearest character. Hands back how far he is: 0 near to 4 far. */
static int look_at_nearest(Actor *a)
{
    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    a->boss.hero_direction = (u16)ActorHeroDirection4(a, a->boss.nearest_hero);
    return ActorNearnessOfHero(a, a->boss.nearest_hero);
}

/* The script for its variant, its mode and the direction. */
static const u8 *script_in_row(const u16le *links, const Actor *a)
{
    int second = a->boss.mode == SECOND_MODE;

    return boss_script(links, (a->boss.variant * 2 + second) * 4 + a->boss.hero_direction);
}

/* Notes new colours for its two sets, and lets both fade there. */
static void fade_both(int first, int second, int second_shown, int steps)
{
    g.colour_row_palettes[SET_FIRST] = (u8)first;
    g.colour_row_palettes[SET_SECOND] = (u8)second;
    EffectFadeStart(steps, first, SET_FIRST);
    EffectFadeStart(steps, second_shown, SET_SECOND);
}

/*
 * @routine C2:42E1 EnemyRecolourStartMarked
 * @routine C2:42E4 EnemyRecolourStart
 * WHAT IT DOES: Start of the boss, in its first mode.
 */
void EnemyRecolourStart(Actor *a)
{
    a->boss.mode = FIRST_MODE;
}

/*
 * @routine C2:42E8 EnemyRecolourChooseMove
 * WHAT IT DOES: Picks the boss's next move by the nearest character's distance and direction, for a near one also by chance.
 */
const u8 *EnemyRecolourChooseMove(Actor *a)
{
    const u16le *links = data.recolour_moves_far;

    if (look_at_nearest(a) < 2)
        links = ActorRandom(2) == 0 ? data.recolour_moves_near_rare : data.recolour_moves_near;
    return boss_script_by_direction(links, a);
}

/*
 * @routine C2:4330 EnemyRecolourHalfGone
 * WHAT IT DOES: Changes the boss to its second mode once half its hit points are gone. True when it changed.
 */
static bool changes_mode(Actor *a)
{
    if (a->boss.mode != FIRST_MODE || a->hit_points > a->hit_points_most / 2)
        return false;
    a->boss.mode = SECOND_MODE;
    return true;
}

/* An attack from farther off for which nothing speaks: one time in 17, of two scripts the first one time in three. */
static const u8 *seldom(const Actor *a)
{
    if (ActorRandom(16) != 0)
        return NULL;
    if (ActorRandom(2) == 0)
        return boss_script(data.recolour_scripts, RECOLOUR_SELDOM);
    return boss_script(data.recolour_scripts, a->boss.variant == 0 ? RECOLOUR_SELDOM_FIRST : RECOLOUR_SELDOM_OTHERS);
}

/*
 * @routine C2:4341 EnemyRecolourChooseAttack
 * WHAT IT DOES: Picks the boss's next attack: the change to its second mode, one for a character close by, one for a character
 * in line with it, or seldom one for no reason. NULL for none.
 */
const u8 *EnemyRecolourChooseAttack(Actor *a)
{
    const u8 *script = NULL;
    int away;

    if (changes_mode(a))
        return boss_script(data.recolour_mode_scripts, a->boss.variant);
    away = look_at_nearest(a);
    if (away == 0 && ActorRandom(1) == 0)
        return boss_script(data.recolour_attacks_close, a->boss.variant * 2 + ActorRandom(1));
    if (away < 2)
        return script_in_row(ActorRandom(1) == 0 ? data.recolour_attacks_near_b : data.recolour_attacks_near_a, a);
    if (!ActorIsOffHeroLines(a, a->boss.nearest_hero))
        script = script_in_row(data.recolour_attacks_in_line, a);
    return script != NULL ? script : seldom(a);
}

/*
 * @routine C2:4413 EnemyRecolourNearEnough
 * WHAT IT DOES: Tells the script whether it may stop waiting for a character. The first variant never waits; the others until
 * one is less than five steps of 16 dots away, 24 frames at least and 60 at most.
 */
bool EnemyRecolourNearEnough(Actor *a)
{
    enum { LEAST = 24, MOST = 60, NEAR = 5 };

    if (a->boss.variant == 0)
        return true;
    if (a->boss.frames < LEAST)
        return false;
    if (a->boss.frames >= MOST)
        return true;
    ActorLookAtNearestFour(a);
    return ActorDistanceSteps(a, a->boss.nearest_hero) < NEAR;
}

/*
 * @routine C2:4437 EnemyRecolourChange
 * WHAT IT DOES: Fades it to its other colours; the first variant has none.
 */
void EnemyRecolourChange(Actor *a)
{
    if (a->boss.variant != 0)
        fade_both(0x1C, 0x1D, 0x1D, 16);
}

/*
 * @routine C2:4467 EnemyRecolourChangeDone
 * WHAT IT DOES: Tells the script whether the change of colours has had its time.
 */
bool EnemyRecolourChangeDone(Actor *a)
{
    enum { TIME = 16 };

    return a->boss.variant == 0 || a->boss.frames >= TIME;
}

/*
 * @routine C2:4477 EnemyRecolourChangeBack
 * WHAT IT DOES: Fades it to another two sets of colours.
 * HOW: Both sets fade to the first one's colours, a mistake of the original; the right ones for the second are noted, and come
 * when the colours are loaded again.
 */
void EnemyRecolourChangeBack(Actor *a)
{
    (void)a;
    fade_both(0x1E, 0x1F, 0x1E, 22);
}

/*
 * @routine C2:44A2 EnemyRecolourGlide
 * WHAT IT DOES: Movement each frame: goes on at its speed and slips along what bars it.
 */
void EnemyRecolourGlide(Actor *a)
{
    ActorMoveChoosing(a, true);
}
