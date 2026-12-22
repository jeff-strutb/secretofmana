/* enemy_skimmer.c: a boss that floats low over the ground: its start, its moves and attacks, and its picture on the ground. */
#include "actor/enemy_skimmer.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_move.h"
#include "actor/actor_strikes.h"
#include "actor/boss_scripts.h"
#include "actor/color_sets.h"
#include "audio/orders.h"
#include "menu/actor_values.h"

enum { HEIGHT = 63, GROUND_WEAPON = 0x64 };
enum { GROUND_START, GROUND_FOLLOWS };
enum { OWNER_GONE = 6 };        /* his state from when he bursts on */
enum { MIRRORED = LOOK_MIRROR_ACROSS | LOOK_MIRROR_DOWN };
enum { MODES = 5, MODE_NUMBER = 0x00FF, MAY_CHANGE = 0x8000 };  /* boss.mode */

/*
 * @routine C2:6678 EnemySkimmerGroundPicture
 * WHAT IT DOES: Gives the picture on the ground the animation that goes with the boss's own picture, for four of them; with
 * any other nothing changes. The boss's animations tell the number in his picture_shift_x.
 */
static void EnemySkimmerGroundPicture(Actor *a)
{
    enum { PICTURES = 4 };
    u8 picture = (u8)a->boss.owner->boss.picture_shift_x;

    for (int i = 0; i < PICTURES; i++) {
        if (data.skimmer_ground_pictures[i] == picture) {
            ActorSetAnimation(a, data.skimmer_ground_animations[i]);
            return;
        }
    }
}

/*
 * @routine C2:6630 EnemySkimmerGroundFollow
 * WHAT IT DOES: The picture on the ground stays under the boss and is mirrored as he is; it strikes whoever stands in it, and
 * the hit is the boss's. True once he bursts.
 */
static bool EnemySkimmerGroundFollow(Actor *a)
{
    const Boss *boss = &a->boss.owner->boss;

    ActorOwnerHitsHero(a);
    if (boss->state >= OWNER_GONE)
        return true;
    set_whole(&a->boss.place_x, whole(boss->place_x));
    set_whole(&a->boss.place_y, whole(boss->place_y));
    a->boss.look = (u16)((a->boss.look & ~MIRRORED) | (boss->look & MIRRORED));
    EnemySkimmerGroundPicture(a);
    return false;
}

/*
 * @routine C2:661C EnemySkimmerGroundStart
 * WHAT IT DOES: Brings the picture on the ground into play.
 */
static void EnemySkimmerGroundStart(Actor *a)
{
    boss_show(a, true);
    ActorSetAnimation(a, 0xC7);
    set_whole(&a->boss.altitude, 0);
    a->boss.state = GROUND_FOLLOWS;
}

/*
 * @routine C2:6610 EnemySkimmerGroundUpdate
 * WHAT IT DOES: Runs the picture on the ground; true when it may go.
 */
static bool EnemySkimmerGroundUpdate(Actor *a)
{
    if (a->boss.state == GROUND_START)
        EnemySkimmerGroundStart(a);
    return EnemySkimmerGroundFollow(a);
}

/*
 * @routine C2:6501 EnemySkimmerStart
 * WHAT IT DOES: Start of the boss: its height and the picture on the ground below it, which strikes as weapon 0x64.
 * HOW: An actor is always free for the picture: the boss has its map to itself. The original cleared the mode in the
 * picture's record and not in the boss's; his is 0 all the same, as every record is when a map starts.
 */
void EnemySkimmerStart(Actor *a)
{
    Actor *picture = ActorMake(EnemySkimmerGroundUpdate, 0xB901);

    set_whole(&a->boss.altitude, HEIGHT);
    picture->boss.owner = a;
    StatusActorSetWeapon(picture, GROUND_WEAPON);
}

/*
 * @routine C2:6520 EnemySkimmerChooseMove
 * WHAT IT DOES: Picks the boss's next move: within 6 steps of the nearest character by his direction from one table, from 8 on
 * from another; in between it is always the same one.
 */
const u8 *EnemySkimmerChooseMove(Actor *a)
{
    int far;

    ActorLookAtNearestEight(a);
    far = ActorDistanceSteps(a, a->boss.nearest_hero);
    if (far < 6)
        return boss_script_by_direction(data.skimmer_moves_near, a);
    if (far < 8)
        return boss_script(data.skimmer_scripts, SKIMMER_MIDDLE);
    return boss_script_by_direction(data.skimmer_moves_far, a);
}

/*
 * @routine C2:654B EnemySkimmerChooseAttack
 * @routine C2:6593 EnemySkimmerAttackMode0
 * @routine C2:65A1 EnemySkimmerAttackMode1
 * @routine C2:65AF EnemySkimmerAttackMode2
 * @routine C2:65BD EnemySkimmerAttackMode3
 * @routine C2:65CB EnemySkimmerAttackMode4
 * WHAT IT DOES: Picks the boss's next attack: one of the two or three scripts of the mode it is in.
 * HOW: One time in three, if the mode's top bit is set, it changes to another mode instead, unless the number drawn is that of
 * the mode it is in already. No script sets that bit; the mode changes only by skimmer_moves_far.
 */
const u8 *EnemySkimmerChooseAttack(Actor *a)
{
    const struct { const u16le *scripts; int count; } attacks[MODES] = {
        { data.skimmer_attacks_0, 2 }, { data.skimmer_attacks_1, 3 }, { data.skimmer_attacks_2, 3 },
        { data.skimmer_attacks_3, 3 }, { data.skimmer_attacks_4, 3 }
    };
    int mode = a->boss.mode & MODE_NUMBER;

    ActorLookAtNearestEight(a);
    if (ActorRandom(2) == 0 && (a->boss.mode & MAY_CHANGE)) {
        int other = ActorRandom(MODES - 1);

        if (other != mode)
            return boss_script(data.skimmer_mode_scripts, other);
    }
    return boss_script_by_chance(attacks[mode].scripts, attacks[mode].count);
}

/*
 * @routine C2:65DD EnemySkimmerPlainColours
 * WHAT IT DOES: Gives the boss its usual colours.
 */
void EnemySkimmerPlainColours(Actor *a)
{
    (void)a;
    EffectColorsSet(0x38, 15);
}

/*
 * @routine C2:65E7 EnemySkimmerFly
 * WHAT IT DOES: Moves the boss by its speed for one frame, slipping along what bars it.
 */
void EnemySkimmerFly(Actor *a)
{
    ActorMoveChoosing(a, true);
}

/*
 * @routine C2:65ED EnemySkimmerModeColours
 * WHAT IT DOES: Shows the mode the boss is in by its colours, which come in slowly, with a sound.
 */
void EnemySkimmerModeColours(Actor *a)
{
    enum { FIRST_COLOURS = 0x78, MODE_SET = 14 };
    int colours = a->boss.mode + FIRST_COLOURS;

    g.colour_row_palettes[MODE_SET] = (u8)colours;
    EffectFadeStart(0x20, colours, MODE_SET);
    SoundPlayEffect(0x86, true, 0);
}
