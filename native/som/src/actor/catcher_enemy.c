/* catcher_enemy.c: the boss that catches a character and holds him: its moves and attacks, the hold, and its end. */
#include "actor/catcher_enemy.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_defeat.h"
#include "actor/actor_math.h"
#include "actor/color_sets.h"
#include "actor/enemy_script.h"
#include "audio/orders.h"
#include "data/data.h"
#include "engine/objects.h"
#include "menu/actor_death.h"
#include "menu/actor_values.h"
#include "menu/record_setup.h"
#include "plus/bosses.h"
#include "plus/plus.h"

/* boss.mode: what it is about */
enum { AT_REST, HUNTING, HOLDING };

enum {
    ACT_HELD = 0x24,
    ANIMATION_HELD = 0xA4,                  /* what a character shows who is held */
    LOOK_NOT_DRAWN = 0x80,                  /* Actor.look_flags */
    HOLD_TIME = 32
};

/* How far inside the screen it must be to catch somebody. */
enum { SCREEN_LEFT = 0x40, SCREEN_RIGHT = 0xC0, SCREEN_TOP = 0x40, SCREEN_BOTTOM = 0xA0 };

static const u8 *script_of(const u16le *links, int entry)
{
    return data_at(SET_ENEMY_SCRIPTS, links[entry]);
}

/* The character it is after, or holds. */
static Actor *its_hero(const Actor *a)
{
    return &g.actors[a->boss.nearest_hero];
}

/* "New Game +": it does not catch him while a blow or something else has thrown him into a pose. */
static bool gets_away(const Actor *hero) { return plus(PLUS_TONPOLE_TRIO_VENGEANCE) && (hero->deed & DEED_POSE); }

static void hold(Actor *hero)
{
    hero->condition |= AILMENT_FLINCHES;
    hero->ailment_timers[TIMER_DOWN] = HOLD_TIME;
}

/* Ends the hold at once, and lets the character be seen again. */
static void release(Actor *hero)
{
    hero->ailment_timers[TIMER_DOWN] = 1;
    hero->look_flags &= (u8)~LOOK_NOT_DRAWN;
    if (plus(PLUS_TONPOLE_TRIO_VENGEANCE))
        hero->condition &= (u16)~AILMENT_POISONED;
}

/* ---- its end ---- */

/*
 * @routine C2:5FE0 EnemyCatcherDeathStart
 * WHAT IT DOES: First state of the beaten boss: a last animation, and whoever is held comes free. The next state begins in
 * the same frame.
 */
bool EnemyCatcherDeathStart(Actor *a)
{
    if (plus(PLUS_TONPOLE_TRIO_VENGEANCE))
        plus_boss_avenged(a);
    ActorSetAnimation(a, 0xAE);
    a->boss.state++;
    a->boss.frames = 0;
    EnemyCatcherFree(a);
    return EnemyCatcherDeathEvent(a);
}

/*
 * @routine C2:5FF1 EnemyCatcherDeathEvent
 * WHAT IT DOES: After 36 frames starts the event that belongs to the boss's end, and gives the reward.
 */
bool EnemyCatcherDeathEvent(Actor *a)
{
    if (a->boss.frames == 36) {
        a->boss.frames = 0;
        a->boss.state++;
        EnemyStartEvent(a->boss.end_event);
        StatusEnemyBeaten(a);
    }
    return false;
}

/*
 * @routine C2:600F EnemyCatcherDeathVanish
 * WHAT IT DOES: 24 frames later the boss begins to flicker, without its shadow.
 */
bool EnemyCatcherDeathVanish(Actor *a)
{
    if (a->boss.frames >= 24) {
        a->boss.frames = 0;
        a->boss.state++;
        a->boss.flags |= ACTOR_FLICKERS;
        a->boss.shadow_size = 0;
    }
    return false;
}

/*
 * @routine C2:602D EnemyCatcherDeathEnd
 * WHAT IT DOES: Last state of the beaten boss: after 24 more frames it may go.
 */
bool EnemyCatcherDeathEnd(Actor *a)
{
    return a->boss.frames >= 24;
}

/* ---- its start, moves and attacks ---- */

/*
 * @routine C2:603B EnemyCatcherStartMarked
 * @routine C2:603E EnemyCatcherStart
 * WHAT IT DOES: Start of the boss: the first form begins at rest, the second hunting.
 * HOW: The first of the two, only in the US version, just named the bank of its pictures.
 */
void EnemyCatcherStart(Actor *a)
{
    a->boss.mode = a->boss.variant;
    a->boss.body_size = 16;
}

/*
 * @routine C2:6059 EnemyCatcherMoveAtRest
 * WHAT IT DOES: The move while the boss is at rest; it wakes when it has lost half its hit points.
 */
static const u8 *move_at_rest(Actor *a)
{
    if (ActorOwnLoss(a) < 2)
        return script_of(data.catcher_scripts, CATCHER_REST);
    a->boss.mode = HUNTING;
    return script_of(data.catcher_scripts, CATCHER_WAKE);
}

/*
 * @routine C2:6073 EnemyCatcherMoveHunting
 * WHAT IT DOES: The move while the boss hunts: by the nearest character's distance and direction. The one for a character
 * close by is not taken twice running.
 */
static const u8 *move_hunting(Actor *a)
{
    int steps, direction;

    ActorLookAtNearestFour(a);
    steps = ActorDistanceSteps(a, a->boss.nearest_hero);
    direction = a->boss.hero_direction;
    if (steps < 3) {
        const u8 *script = script_of(data.catcher_near_moves, direction);

        if (script != a->boss.script)
            return script;
    }
    return script_of(steps < 4 ? data.catcher_middle_moves : data.catcher_far_moves, direction);
}

/*
 * @routine C2:604B EnemyCatcherChooseMove
 * @routine C2:60B7 EnemyCatcherMoveHolding
 * WHAT IT DOES: Picks the boss's next move by what it is about; while it holds somebody it is always the same.
 */
const u8 *EnemyCatcherChooseMove(Actor *a)
{
    switch (a->boss.mode) {
    case AT_REST:
        return move_at_rest(a);
    case HUNTING:
        return move_hunting(a);
    default:
        return script_of(data.catcher_scripts, CATCHER_HOLDING);
    }
}

static bool well_on_screen(const Actor *a)
{
    return a->screen_x >= SCREEN_LEFT && a->screen_x < SCREEN_RIGHT
        && a->screen_y >= SCREEN_TOP && a->screen_y < SCREEN_BOTTOM;
}

/* True when the character is on the same ground as the boss and nothing else goes on with him.
   The original compares two bytes at a time, so each question has a second one beside it: both must have, or not have, a
   new frame of the body; no missile of his may fly; he must not be hidden; and one who is held already is let off only
   while the byte behind Actor.act is 0. */
static bool can_be_caught(const Actor *a, const Actor *hero)
{
    if (hero->plane != a->plane || hero->new_frame != a->new_frame)
        return false;
    if (hero->effect != EFFECT_NONE || hero->missiles_fly || hero->look_flags != 0 || hero->hidden != 0)
        return false;
    return !(hero->act == ACT_HELD && hero->extra_force == 0);
}

/*
 * @routine C2:60CE EnemyCatcherAttackHunting
 * WHAT IT DOES: The attack while the boss hunts: a turn, the catch, or an attack from afar.
 * HOW: Very near, one time in three it only turns. If the character is not far, in line with the boss and free, and the
 * boss well inside the screen, it catches him and goes over to holding. Else, once it has lost half its hit points, it
 * attacks from afar, each form in its own way.
 */
static const u8 *attack_hunting(Actor *a)
{
    int nearness;

    ActorLookAtNearestFour(a);
    nearness = ActorNearnessOfHero(a, a->boss.nearest_hero);
    if (nearness < 2 && ActorRandom(2) == 0)
        return script_of(data.catcher_near_moves, a->boss.hero_direction);
    if (nearness < 4 && !ActorIsOffHeroLines(a, a->boss.nearest_hero) && well_on_screen(a)
        && can_be_caught(a, its_hero(a))) {
        a->boss.mode = HOLDING;
        return script_of(data.catcher_catch_scripts, a->boss.hero_direction);
    }
    if (ActorOwnLoss(a) < 2)
        return NULL;
    return script_of(data.catcher_scripts, a->boss.variant == 0 ? CATCHER_FAR_ATTACK : CATCHER_FORM2_FAR_ATTACK);
}

/*
 * @routine C2:60BB EnemyCatcherChooseAttack
 * @routine C2:60C9 EnemyCatcherAttackAtRest
 * @routine C2:6170 EnemyCatcherAttackHolding
 * WHAT IT DOES: Picks the boss's next attack by what it is about; at rest and while it holds somebody it is always the
 * same, for the second the script of its rest.
 */
const u8 *EnemyCatcherChooseAttack(Actor *a)
{
    switch (a->boss.mode) {
    case AT_REST:
        return script_of(data.catcher_scripts, CATCHER_REST_ATTACK);
    case HUNTING:
        return attack_hunting(a);
    default:
        return script_of(data.catcher_scripts, CATCHER_REST);
    }
}

/*
 * @routine C2:6175 EnemyCatcherHurtScript
 * WHAT IT DOES: The script to go on with when the boss is struck, by what it is about.
 */
const u8 *EnemyCatcherHurtScript(Actor *a)
{
    return script_of(data.catcher_hurt_scripts, a->boss.mode);
}

/*
 * @routine C2:617F EnemyCatcherCleanUp
 * WHAT IT DOES: What the boss has to put right when it ends: whoever it holds comes free.
 */
void EnemyCatcherCleanUp(Actor *a)
{
    EnemyCatcherFree(a);
}

/* ---- named by its steps ---- */

/*
 * @routine C2:6183 EnemyCatcherSetWeapon
 * WHAT IT DOES: Script order: gives the boss the attack values of its form.
 */
void EnemyCatcherSetWeapon(Actor *a)
{
    StatusActorSetWeapon(a, a->boss.variant == 0 ? 0x25 : 0x26);
}

/*
 * @routine C2:619A EnemyCatcherReady
 * WHAT IT DOES: Tells whether the boss may go on with its script: the second form always, the first when the nearest
 * character is under 64 dots away.
 */
bool EnemyCatcherReady(Actor *a)
{
    if (a->boss.variant != 0)
        return true;
    ActorLookAtNearestFour(a);
    return ActorDistanceSteps(a, a->boss.nearest_hero) < 4;
}

/*
 * @routine C2:61B1 EnemyCatcherRandomWay
 * WHAT IT DOES: Script order: a random speed, across and down each -1, 0 or 1 dot a frame.
 */
void EnemyCatcherRandomWay(Actor *a)
{
    set_whole(&a->boss.speed_x, (s16)(ActorRandom(2) - 1));
    set_whole(&a->boss.speed_y, (s16)(ActorRandom(2) - 1));
}

/*
 * @routine C2:61D0 EnemyCatcherCatch
 * WHAT IT DOES: Script order: catches the character the boss is after. If something else goes on with him, the script goes
 * on one step further and the boss hunts again.
 */
void EnemyCatcherCatch(Actor *a)
{
    Actor *hero = its_hero(a);

    if (hero->effect == EFFECT_NONE && hero->look_flags == 0 && hero->act != ACT_HELD && !gets_away(hero)) {
        hero->act = ACT_HELD;
        hold(hero);
        if (plus(PLUS_TONPOLE_TRIO_VENGEANCE)) {
            hero->ailment_timers[TIMER_DOWN] = hero->ailment_timers[TIMER_DRAIN] = ACT_HELD;
            hero->condition &= (u16)~(AILMENT_MOOGLE | AILMENT_TINY | AILMENT_PETRIFIED | AILMENT_FROZEN);
        }
        return;
    }
    EnemySkipNextStep(a);
    a->boss.mode = HUNTING;
}

/*
 * @routine C2:620D EnemyCatcherHideHeld
 * WHAT IT DOES: Takes the held character out of sight and holds him on, if he shows that he is held. In a "New Game +" he is digested,
 * which costs him hit points as poison does.
 */
void EnemyCatcherHideHeld(Actor *a)
{
    Actor *hero = its_hero(a);

    if (hero->effect != EFFECT_NONE || hero->animation != ANIMATION_HELD)
        return;
    if (hero->look_flags != 0 && !plus(PLUS_TONPOLE_TRIO_VENGEANCE))
        return;
    hero->look_flags |= LOOK_NOT_DRAWN;
    hold(hero);
    if (plus(PLUS_TONPOLE_TRIO_VENGEANCE)) {
        hero->condition |= AILMENT_POISONED;
        hero->condition_in_force |= AILMENT_POISONED;           /* neither told nor seen */
    }
}

/*
 * @routine C2:6242 EnemyCatcherSpit
 * WHAT IT DOES: Script order: lets the held character go, who falls, and hunts again.
 * HOW: That he falls was to depend on the boss not being beaten. The original looks at the wrong half of its ailments: it
 * depends on the boss not being confused. In a "New Game +" it is the character who must not have died, and he falls on his knees.
 */
void EnemyCatcherSpit(Actor *a)
{
    Actor *hero = its_hero(a);

    a->boss.mode = HUNTING;
    if (plus(PLUS_TONPOLE_TRIO_VENGEANCE)) {
        if (hero->effect != EFFECT_NONE || (hero->condition & AILMENT_DEAD))
            return;
        hero->act = 0x06;
    } else if (hero->effect == EFFECT_NONE && !(a->condition & AILMENT_CONFUSED)) {
        hero->act = 0x0E;
    }
    release(hero);
}

/*
 * @routine C2:6273 EnemyCatcherFree
 * WHAT IT DOES: Lets the held character go without more ado, and puts the boss's colours right.
 */
void EnemyCatcherFree(Actor *a)
{
    if (!plus(PLUS_TONPOLE_TRIO_VENGEANCE) || a->boss.mode != HUNTING)
        release(its_hero(a));
    EnemyCatcherColours(a);
}

/*
 * @routine C2:6292 EnemyCatcherLoadValues
 * WHAT IT DOES: Script order: loads the values of enemy number 0x7A into the boss's record.
 */
void EnemyCatcherLoadValues(Actor *a)
{
    EnemySetUpRecord(a, 0x7A);
}

/*
 * @routine C2:629C EnemyCatcherColours
 * WHAT IT DOES: Loads the boss's usual colours, those of its form, and starts song 4.
 */
void EnemyCatcherColours(Actor *a)
{
    EffectColorsSet(0x31 + 2 * a->boss.variant, a->boss.palettes[0]);
    SoundPlaySong(4, 0, 4, 0, 15);
}
