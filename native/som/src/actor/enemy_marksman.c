/* enemy_marksman.c: a boss that lines up with a character and shoots along his row: moves, attacks, shooting, its end. */
#include "actor/enemy_marksman.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_colours.h"
#include "actor/actor_defeat.h"
#include "actor/actor_math.h"
#include "actor/actor_move.h"
#include "actor/boss_scripts.h"
#include "actor/color_sets.h"
#include "actor/enemy_script.h"
#include "menu/actor_death.h"
#include "sprite/script_run.h"

enum { FIRST_VARIANT, SECOND_VARIANT, THIRD_VARIANT };

/* Whether the boss is on the character's line or up to 31 dots below it. */
static bool in_row(const Actor *a)
{
    int below = whole(a->boss.place_y) - boss_target(a)->y;

    return below >= 0 && below < 32;
}

/* Whether the boss is down to half of its hit points or less. */
static bool worn_down(const Actor *a)
{
    return ActorOwnLoss(a) >= 2;
}

/*
 * @routine C2:70B3 EnemyMarksmanStart
 * WHAT IT DOES: Start of the boss: 32 dots high. The third variant ends as other enemies do, without states of its own.
 */
void EnemyMarksmanStart(Actor *a)
{
    set_whole(&a->boss.altitude, 32);
    if (a->boss.variant == THIRD_VARIANT)
        a->boss.end_routines = NULL;
}

/*
 * @routine C2:7303 EnemyMarksmanFindRow
 * WHAT IT DOES: Finds the character whose line is nearest to the boss's, of those in play who have not fallen. With nobody
 * left it is the first.
 */
static void EnemyMarksmanFindRow(Actor *a)
{
    int nearest = 0x7FF;

    a->boss.nearest_hero = 0;
    for (int number = 0; number < HEROES; number++) {
        const Actor *hero = &g.actors[number];
        int apart = hero->y - whole(a->boss.place_y);

        if (hero->state != 1 || (hero->condition & AILMENT_DEAD))
            continue;
        if (apart < 0)
            apart = -apart;
        if (apart < nearest) {
            nearest = apart;
            a->boss.nearest_hero = (u16)number;
        }
    }
}

/*
 * @routine C2:70C5 EnemyMarksmanChooseMove
 * WHAT IT DOES: Picks the boss's next move by where the character nearest to its row is: left or right of it, on its row or
 * not. One on the same column counts as on the right here.
 */
const u8 *EnemyMarksmanChooseMove(Actor *a)
{
    bool right;

    EnemyMarksmanFindRow(a);
    right = boss_target(a)->x >= whole(a->boss.place_x);
    if (in_row(a))
        return boss_script(data.marksman_scripts, right ? MARKSMAN_RIGHT_ON_ROW : MARKSMAN_LEFT_ON_ROW);
    return boss_script(data.marksman_scripts, right ? MARKSMAN_RIGHT_OFF_ROW : MARKSMAN_LEFT_OFF_ROW);
}

/*
 * @routine C2:712D EnemyMarksmanAttackFirst
 * WHAT IT DOES: The first variant's attack: on the character's row the script for his side. Off the row that from another
 * pair, or a fixed one while there is no magic on the boss.
 */
static const u8 *EnemyMarksmanAttackFirst(const Actor *a, bool right)
{
    if (in_row(a))
        return boss_script(data.marksman_attacks_first, right ? 0 : 1);
    if (a->magic == 0)
        return boss_script(data.marksman_scripts, MARKSMAN_RAISE);
    return boss_script(data.marksman_attacks_first, right ? 2 : 3);
}

/*
 * @routine C2:7172 EnemyMarksmanAttackSecond
 * WHAT IT DOES: The second variant's attack: on the character's row one of three scripts for his side by chance. Off the row a
 * fixed one while there is no magic on the boss; else, by his side, the first of two, or either once the boss is worn
 * down.
 */
static const u8 *EnemyMarksmanAttackSecond(const Actor *a, bool right)
{
    const u16le *off_row = right ? data.marksman_off_right_second : data.marksman_off_left_second;

    if (in_row(a))
        return boss_script_by_chance(right ? data.marksman_right_second : data.marksman_left_second, 3);
    if (a->magic == 0)
        return boss_script(data.marksman_scripts, MARKSMAN_RAISE);
    return worn_down(a) ? boss_script_by_chance(off_row, 2) : boss_script(off_row, 0);
}

/*
 * @routine C2:71F3 EnemyMarksmanAttackThird
 * WHAT IT DOES: The third variant's attack: on the character's row one of two scripts for his side by chance. Off the row a
 * fixed one while the boss has no wall against spells, another while there is no magic on it; else a script by the
 * side and by whether the boss is worn down.
 */
static const u8 *EnemyMarksmanAttackThird(const Actor *a, bool right)
{
    if (in_row(a))
        return boss_script_by_chance(right ? data.marksman_right_third : data.marksman_left_third, 2);
    if (!(a->shields & SHIELD_SPELL_WALL))
        return boss_script(data.marksman_scripts, MARKSMAN_WALL);
    if (a->magic == 0)
        return boss_script(data.marksman_scripts, MARKSMAN_RAISE);
    return boss_script(right ? data.marksman_off_right_third : data.marksman_off_left_third, worn_down(a) ? 1 : 0);
}

/*
 * @routine C2:7110 EnemyMarksmanChooseAttack
 * WHAT IT DOES: Picks the boss's next attack against the character nearest to its row, for each variant in another way.
 */
const u8 *EnemyMarksmanChooseAttack(Actor *a)
{
    bool right;

    EnemyMarksmanFindRow(a);
    right = boss_target(a)->x > whole(a->boss.place_x);
    switch (a->boss.variant) {
    case FIRST_VARIANT:
        return EnemyMarksmanAttackFirst(a, right);
    case SECOND_VARIANT:
        return EnemyMarksmanAttackSecond(a, right);
    default:                    /* THIRD_VARIANT */
        return EnemyMarksmanAttackThird(a, right);
    }
}

/*
 * @routine C2:7273 EnemyMarksmanShotColours
 * WHAT IT DOES: Loads the colours of the shot.
 */
void EnemyMarksmanShotColours(Actor *a)
{
    (void)a;
    EffectColorsSet(0x58, 15);
}

/*
 * @routine C2:727D EnemyMarksmanEndStart
 * WHAT IT DOES: First state of the boss's end: once nothing is under way on it, its last animation, turned the way it flew
 * last, one set of colours instead of two, and the flash all bosses' ends begin with. It no longer meets walls.
 */
bool EnemyMarksmanEndStart(Actor *a)
{
    enum { TAKEN_AWAY = LOOK_MEETS_WALLS | LOOK_MIRROR_ACROSS | LOOK_MIRROR_DOWN };

    if (a->effect != EFFECT_NONE)
        return false;
    a->boss.state++;
    ActorSetAnimation(a, 0x10A);
    a->boss.look = (u16)((a->boss.look & ~TAKEN_AWAY) | (a->boss.mode != 0 ? LOOK_MIRROR_ACROSS : 0));
    a->boss.palettes[0] = a->boss.palettes[1];
    a->boss.palettes[1] = 0;
    a->boss.palettes[2] = 0;
    EnemyDefeatFlash(a);
    return false;
}

/*
 * @routine C2:72C1 EnemyMarksmanEndBursts
 * WHAT IT DOES: Second state of the boss's end: 48 frames with a blast every fourth, while its colours run. In frame 24 its
 * event is started and the fight is settled. After them its shadow goes, the screen stops shaking and the next state follows.
 */
bool EnemyMarksmanEndBursts(Actor *a)
{
    enum { EVENT_FRAME = 24, LAST_FRAME = 48, END_EVENT = 0x7F8, STOP_SHAKING = 0x8A };

    if (EnemyEndWaits(a, EVENT_FRAME))
        return false;
    if (a->boss.frames == EVENT_FRAME) {
        EnemyStartEvent(END_EVENT);
        StatusEnemyBeaten(a);
    }
    if (a->boss.frames < LAST_FRAME) {
        if (a->boss.frames % 4 == 0)
            ActorMakeFlashNear(a);
        ActorTurnRowColours(a);
        return false;
    }
    a->boss.shadow_size = 0;
    a->boss.state++;
    a->boss.frames = 0;
    ActorAskForMessage(STOP_SHAKING, 0);
    return false;
}

/*
 * @routine C2:72FF EnemyMarksmanEndLast
 * WHAT IT DOES: Last state of the boss's end, the one all bosses share. True when the boss may go.
 */
bool EnemyMarksmanEndLast(Actor *a)
{
    return EnemyDefeatVanishOwn(a);
}

/*
 * @routine C2:734B EnemyMarksmanGoToRow
 * WHAT IT DOES: Moves the boss up or down by two dots a frame until it is on the character's row; true then.
 */
bool EnemyMarksmanGoToRow(Actor *a)
{
    if (in_row(a))
        return true;
    set_whole(&a->boss.speed_y, boss_target(a)->y < whole(a->boss.place_y) ? -2 : 2);
    ActorMoveChoosing(a, true);
    set_whole(&a->boss.speed_y, 0);
    return false;
}

/*
 * @routine C2:7388 EnemyMarksmanIsNear
 * WHAT IT DOES: Tells whether the character is less than 64 dots away to the left or right.
 */
bool EnemyMarksmanIsNear(Actor *a)
{
    int apart = boss_target(a)->x - whole(a->boss.place_x);

    return apart > -64 && apart < 64;
}

/*
 * @routine C2:73A7 EnemyMarksmanFly
 * WHAT IT DOES: Moves the boss by its speed for one frame, slipping along what bars it.
 */
void EnemyMarksmanFly(Actor *a)
{
    ActorMoveChoosing(a, true);
}

/* The flight in waves: the angle, 1024 to a turn, and the line in the middle. One for all these bosses, as in the original. */
static KEEP u16 wave_angle;
static KEEP s16 wave_middle;

/*
 * @routine C2:73AD EnemyMarksmanWaveStart
 * WHAT IT DOES: Prepares the flight in waves about the line the boss is on.
 */
void EnemyMarksmanWaveStart(Actor *a)
{
    wave_middle = whole(a->boss.place_y);
    wave_angle = 0;
}

/*
 * @routine C2:73B7 EnemyMarksmanWaveFly
 * WHAT IT DOES: One frame of the flight in waves, up to 32 dots above and below the middle line: the way to the line it is to
 * be on becomes its speed down.
 */
void EnemyMarksmanWaveFly(Actor *a)
{
    enum { WAVE_HEIGHT = 32, WAVE_STEP = 32 };
    s32 wave = ActorSine(wave_angle) * WAVE_HEIGHT;

    walk_on_mark_word((u32)wave);
    set_whole(&a->boss.speed_y, (s16)((wave >> 8) + wave_middle - whole(a->boss.place_y)));
    ActorMoveChoosing(a, true);
    wave_angle += WAVE_STEP;
}

/*
 * @routine C2:73E6 EnemyMarksmanShoot
 * WHAT IT DOES: Sends out a shot on the side the boss looks to: 30 dots before it and 40 above, with speed 4 across and 4
 * up. With no actor free there is no shot, and its colours are not loaded.
 */
void EnemyMarksmanShoot(Actor *a)
{
    int ahead = a->boss.look & LOOK_MIRROR_ACROSS ? -1 : 1;
    Actor *shot = ActorMake(EnemyMarksmanShotUpdate, 0xB801);

    if (shot == NULL)
        return;
    set_whole(&shot->boss.place_x, (s16)(whole(a->boss.place_x) + 30 * ahead));
    set_whole(&shot->boss.place_y, (s16)(whole(a->boss.place_y) - 40));
    shot->boss.nearest_hero = a->boss.nearest_hero;
    set_whole(&shot->boss.speed_x, (s16)(4 * ahead));
    set_whole(&shot->boss.speed_y, -4);
    shot->boss.owner = a;
    EnemyMarksmanShotColours(a);
}
