/* holder_enemy.c: the boss that catches a character: its start with the row of parts behind it, its choice of steps and
   moves, the hold, its swaying flight and its end. */
#include "actor/holder_enemy.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_colours.h"
#include "actor/actor_defeat.h"
#include "actor/actor_math.h"
#include "actor/color_sets.h"
#include "actor/enemy_script.h"
#include "actor/trail_parts.h"
#include "data/data.h"
#include "data/tables.h"
#include "engine/object_rest.h"
#include "engine/objects.h"
#include "menu/actor_death.h"
#include "sprite/script_run.h"

enum {
    BODY_SIZE = 2, PLANE = 2,
    SWAY_STEP = 0x20, SWAY_WIDTH = 8,
    ACT_CAUGHT = 0x24, ACT_FREE_AGAIN = 0x0E, HELD_TIME = 0x20,
    LOOK_BURST = LOOK_STORE_TILES | LOOK_FIRST_SLOTS | LOOK_ANIMATED | LOOK_SOLID | 1,
    ANIMATION_BURST = 0x15C, BURST_COLOURS = 0x48, BURST_SET = 15,
    ORDER_STOP_SHAKING = 0x8A
};

/* The middle of the sway, where the boss would be without it. */
static KEEP s16 middle_x, middle_y;

static const u8 *script_of(const u16le *links, int entry)
{
    return data_at(SET_ENEMY_SCRIPTS, links[entry]);
}

/* ---- its start ---- */

/*
 * @routine C2:74F9 EnemyHolderStartMarked
 * @routine C2:74FC EnemyHolderStart
 * WHAT IT DOES: Start of the catching boss: notes the middle of its flight, puts it on the ground and makes the row of parts that
 * trail behind it: eight for the first form, one less for the second. Each belongs to the one before it, and they swing wider
 * from part to part.
 * HOW: It is set up with its map, when there are free actors for all of them.
 */
void EnemyHolderStart(Actor *a)
{
    static const struct { u16 look, angle; u8 width; } parts[] = {
        { 0x1801, 0x0000, 1 }, { 0x1801, 0x00CC, 2 }, { 0x3801, 0x0198, 4 }, { 0x3801, 0x0264, 8 },
        { 0x3801, 0x0330, 8 }, { 0x3801, 0x03FC, 8 }, { 0x3801, 0x04C8, 8 }, { 0x3801, 0x0594, 8 }
    };
    enum { FIRST_FORM_ALONE = 5, FIRST_TURNING = 6 };
    Actor *before = a;
    int i;

    middle_x = whole(a->boss.place_x);
    middle_y = whole(a->boss.place_y);
    a->boss.body_size = BODY_SIZE;
    a->plane = PLANE;
    set_whole(&a->boss.altitude, 0);
    holder_own(a)->signal = 0;

    for (i = 0; i < COUNT(parts); i++) {
        Actor *part;

        if (i == FIRST_FORM_ALONE && a->boss.variant != 0)
            continue;
        part = ActorMake(i < FIRST_TURNING ? EnemyTrailUpdate : EnemyTrailTurningUpdate, parts[i].look);
        part->boss.owner = before;
        trail_own(part)->angle = parts[i].angle;
        trail_own(part)->width = parts[i].width;
        if (i >= FIRST_TURNING)
            part->boss.variant = (u16)(i - FIRST_TURNING);
        before = part;
    }
}

/* ---- its choices ---- */

/*
 * @routine C2:7605 EnemyHolderChooseStep
 * WHAT IT DOES: Picks the direction of the boss's next step, turning by a quarter at most: one time in four the one it has already,
 * else that of the nearest character, or if that is just behind it the one before or after it by chance.
 */
const u8 *EnemyHolderChooseStep(Actor *a)
{
    int wanted;

    if (ActorRandom(3) == 0)
        return script_of(data.holder_steps_same, a->boss.hero_direction);

    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    wanted = ActorHeroDirection4(a, a->boss.nearest_hero);
    if (wanted - a->boss.hero_direction == 2 || a->boss.hero_direction - wanted == 2)
        wanted = (ActorRandom(1) == 0 ? wanted + 1 : wanted - 1) & 3;
    a->boss.hero_direction = (u16)wanted;
    return script_of(data.holder_steps_turned, wanted);
}

/*
 * @routine C2:7661 EnemyHolderChooseMove
 * WHAT IT DOES: Picks the boss's next move by how far away the nearest character is, in steps of 16 dots, and which way he stands.
 * Farther off than 3 steps the first form plays, from 6 steps on, one time in eight a script of its own, and the second form one of
 * three by chance.
 */
const u8 *EnemyHolderChooseMove(Actor *a)
{
    int far;

    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    a->boss.hero_direction = (u16)ActorHeroDirection4(a, a->boss.nearest_hero);
    far = ActorDistanceSteps(a, a->boss.nearest_hero);
    if (far < 3)
        return script_of(a->boss.variant == 0 ? data.enemy_holder_near_scripts : data.enemy_holder_near_scripts_2,
                         a->boss.hero_direction);
    if (a->boss.variant != 0)
        return script_of(data.enemy_holder_far_scripts_2, ActorRandom(2));
    if (far >= 6 && ActorRandom(7) == 0)
        return script_of(data.enemy_holder_scripts, HOLDER_RARE);
    return script_of(data.enemy_holder_far_scripts, a->boss.hero_direction);
}

/*
 * @routine C2:76D1 EnemyHolderLookUpTurn
 * WHAT IT DOES: Looks up the script for the direction the character is in.
 */
const u8 *EnemyHolderLookUpTurn(Actor *a)
{
    return script_of(data.enemy_holder_turn_scripts, a->boss.hero_direction);
}

/* ---- the hold ---- */

/*
 * @routine C2:76E3 EnemyHolderCatch
 * WHAT IT DOES: Catches the character the boss is after, so that he can do nothing; only if nothing is under way on him.
 */
void EnemyHolderCatch(Actor *a)
{
    Actor *hero = &g.actors[a->boss.nearest_hero];

    if (hero->effect != 0 || hero->look_flags != 0)
        return;
    hero->act = ACT_CAUGHT;
    hero->look_flags |= OBJECT_HIDDEN;
    hero->condition |= AILMENT_FLINCHES;
    hero->ailment_timers[TIMER_DOWN] = HELD_TIME;
}

/*
 * @routine C2:7A29 EnemyHolderLetGo
 * WHAT IT DOES: Lets the caught character go. He gets up, unless something is under way on him.
 * HOW: The original means to leave that out for a beaten boss too, but looks at the ailment that confuses.
 */
void EnemyHolderLetGo(Actor *a)
{
    Actor *hero = &g.actors[a->boss.nearest_hero];

    if (hero->effect == 0 && !(a->condition & AILMENT_CONFUSED))
        hero->act = ACT_FREE_AGAIN;
    hero->ailment_timers[TIMER_DOWN] = 1;
    hero->look_flags &= (u8)~OBJECT_HIDDEN;
}

/* ---- its flight ---- */

/*
 * @routine C2:773E EnemyHolderMoveMiddle
 * @routine C2:7753 EnemyHolderSwayAcross
 * WHAT IT DOES: What both sways begin with: the middle moves on by the boss's speed, the angle turns, and the boss is that far to
 * the side of the middle. Hands back how far.
 */
static int sway_across(Actor *a)
{
    s32 sway;

    middle_x = (s16)(middle_x + whole(a->boss.speed_x));
    middle_y = (s16)(middle_y + whole(a->boss.speed_y));
    a->boss.mode = (u16)(a->boss.mode + SWAY_STEP);
    sway = ActorSine(a->boss.mode) * SWAY_WIDTH;
    walk_on_mark_word((u32)sway);                   /* the original's last product, which a script may see */
    set_whole(&a->boss.place_x, (s16)(middle_x + (sway >> 8)));
    return sway >> 8;
}

/*
 * @routine C2:7716 EnemyHolderSwayDown
 * @routine C2:776F EnemyHolderSwayWith
 * WHAT IT DOES: Movement each frame: goes on while swaying on a slant, right and down together.
 */
void EnemyHolderSwayDown(Actor *a)
{
    int sway = sway_across(a);

    set_whole(&a->boss.place_y, (s16)(middle_y + sway));
}

/*
 * @routine C2:772A EnemyHolderSwayUp
 * @routine C2:778B EnemyHolderSwayAgainst
 * WHAT IT DOES: Movement each frame: goes on while swaying on the other slant, right and up together.
 */
void EnemyHolderSwayUp(Actor *a)
{
    int sway = sway_across(a);

    set_whole(&a->boss.place_y, (s16)(middle_y - sway));
}

/* ---- its end ---- */

/*
 * @routine C2:7A56 EnemyHolderDeathStart
 * WHAT IT DOES: First step of the boss's end: once nothing is under way on it, it lets the character go and flashes as every boss
 * does.
 */
bool EnemyHolderDeathStart(Actor *a)
{
    if (a->effect != 0)
        return false;
    a->boss.state++;
    EnemyHolderRelease(a);
    EnemyDefeatFlash(a);
    return false;
}

/*
 * @routine C2:7A6B EnemyHolderDeathFlash
 * WHAT IT DOES: Second step of the boss's end: its colours run for 24 frames, then its shadow goes.
 */
bool EnemyHolderDeathFlash(Actor *a)
{
    if (a->boss.frames < 24) {
        ActorTurnRowColours(a);
        return false;
    }
    a->boss.shadow_size = 0;
    a->boss.state++;
    return false;
}

/*
 * @routine C2:7A82 EnemyHolderDeathBurst
 * WHAT IT DOES: Third step of the boss's end: it bursts, and the screen stops shaking.
 */
bool EnemyHolderDeathBurst(Actor *a)
{
    a->boss.state++;
    a->boss.look = LOOK_BURST;
    ActorSetAnimation(a, ANIMATION_BURST);
    a->boss.frames = 0;
    ActorAskForMessage(ORDER_STOP_SHAKING, 0);
    EffectColorsSet(BURST_COLOURS, BURST_SET);
    return false;
}

/*
 * @routine C2:7AAA EnemyHolderDeathVanish
 * WHAT IT DOES: Fourth step of the boss's end: once the burst is over the boss is no longer drawn.
 */
bool EnemyHolderDeathVanish(Actor *a)
{
    if (a->boss.animation_runs != 0)
        return false;
    a->state = 0;
    a->effect_done = 0;
    a->boss.frames = 0;
    a->boss.state++;
    return false;
}

/*
 * @routine C2:7ABD EnemyHolderDeathReward
 * WHAT IT DOES: Fifth step of the boss's end: after 24 frames the party gets what a beaten enemy is worth.
 */
bool EnemyHolderDeathReward(Actor *a)
{
    if (a->boss.frames >= 24) {
        a->boss.state++;
        StatusEnemyBeaten(a);
    }
    return false;
}

/*
 * @routine C2:7AD0 EnemyHolderDeathMessage
 * WHAT IT DOES: Last step of the boss's end: when the characters are free and no window is open, starts the event that follows the
 * fight. Without one the boss stays in this step for good.
 */
bool EnemyHolderDeathMessage(Actor *a)
{
    enum { HELD = 0x80 };

    if (((g.player_hero_bits[0] | g.player_hero_bits[1] | g.player_hero_bits[2]) & HELD) || g.text_status.window_open)
        return false;
    if (a->boss.end_event == 0)
        return false;
    EnemyStartEvent(a->boss.end_event);
    return true;
}
