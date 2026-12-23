/* enemy_phantom.c: a boss one can see through, and the part that goes with it: moves, colours, blending of layers. */
#include "actor/enemy_phantom.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_tiles.h"
#include "actor/boss_scripts.h"
#include "actor/color_sets.h"
#include "plus/plus.h"
#include "video/video.h"

enum { OTHER_SHAPE = 0x0001, TURN = 0x8000 };   /* boss.mode: the shape it is in, and a bit that turns over with each attack */
enum { SHAPE_ROW = 6, SECOND_ROW = 7, PART_SET = 13 };  /* the sets of colours it is shown with, 6 and 7 on the layers */

/* What the part keeps for itself. */
typedef struct __attribute__((may_alias)) PhantomPartOwn {
    u8 colour_step;             /* 0 to 3 */
    u16 animation_seen;         /* the animation it was given last, 0 for none yet */
} PhantomPartOwn;
_Static_assert(sizeof(PhantomPartOwn) <= sizeof(((Boss *)0)->own), "the view must fit into Boss.own");
static inline PhantomPartOwn *phantom_part_own(Actor *a) { return (PhantomPartOwn *)&a->boss.own; }

enum { PART_START, PART_FOLLOWS, PART_WAITS_FOR_END, PART_ENDS };
enum { BOSS_ENDS = 4, BOSS_GONE = 6 };          /* his states from when he is beaten, and from when he bursts on */
enum { ANIMATION_FIRST = 0xFA, ANIMATION_SECOND = 0xFB, ANIMATION_CHANGING = 0xFC, ANIMATION_GONE = 0x133 };

/*
 * @routine C2:6DFB EnemyPhantomChooseMove
 * WHAT IT DOES: Picks the boss's next move. In its first shape it changes to the other one time in five; else it is a script by
 * the character's direction, from one table within eight steps and another beyond. In the other shape there are two
 * tables by direction, the second for when the top bit of the mode is set; where they have none for a direction one of two
 * scripts comes up by chance. With that bit clear it changes back one time in five;
 * in a "New Game +" one time in ten, whatever the bit.
 */
const u8 *EnemyPhantomChooseMove(Actor *a)
{
    const u8 *script;

    if (!(a->boss.mode & OTHER_SHAPE)) {
        if (ActorRandom(plus(PLUS_HARDER_FINAL_BOSS) ? 19 : 4) == 0)
            return boss_script(data.phantom_scripts, PHANTOM_CHANGE);
        ActorLookAtNearestFour(a);
        if (ActorDistanceSteps(a, a->boss.nearest_hero) < 8)
            return boss_script_by_direction(data.phantom_moves_near, a);
        return boss_script_by_direction(data.phantom_moves_far, a);
    }

    ActorLookAtNearestFour(a);
    if (plus(PLUS_DARK_LICH_NETHER_PURSUIT) && ActorRandom(9) == 0)
        return boss_script(data.phantom_scripts, PHANTOM_CHANGE_BACK);
    if (a->boss.mode & TURN) {
        script = boss_script_by_direction(data.phantom_other_moves_turned, a);
        return script != NULL ? script : boss_script_by_chance(data.phantom_spare_moves_turned, 2);
    }
    if (!plus(PLUS_DARK_LICH_NETHER_PURSUIT) && ActorRandom(4) == 0)
        return boss_script(data.phantom_scripts, PHANTOM_CHANGE_BACK);
    script = boss_script_by_direction(data.phantom_other_moves, a);
    return script != NULL ? script : boss_script_by_chance(data.phantom_spare_moves, 2);
}

/*
 * @routine C2:6E82 EnemyPhantomChooseAttack
 * WHAT IT DOES: Picks the boss's next attack: in its first shape in turn one of nine and one of seven by chance; in the other
 * always the same, which brings its head out. In the original it has no attack while the top bit of the mode is set, but the bit
 * stays set, so that the head came out over and over; here a script for the head that is out follows, and the bit is cleared.
 */
const u8 *EnemyPhantomChooseAttack(Actor *a)
{
    if (a->boss.mode & OTHER_SHAPE) {
        if (a->boss.mode & TURN)
            return boss_script_by_chance(data.phantom_spare_moves_turned, 2);
        return boss_script(data.phantom_scripts, PHANTOM_OTHER_ATTACK);
    }
    a->boss.mode ^= TURN;
    if (a->boss.mode & TURN)
        return boss_script_by_chance(data.phantom_attacks_turned, 9);
    return boss_script_by_chance(data.phantom_attacks, 7);
}

/*
 * @routine C2:6EBA EnemyPhantomThirdScript
 * WHAT IT DOES: Finds the script for when the boss is struck, by the shape it is in.
 */
const u8 *EnemyPhantomThirdScript(Actor *a)
{
    return boss_script(data.phantom_scripts, a->boss.mode & OTHER_SHAPE ? PHANTOM_OTHER_STRUCK : PHANTOM_STRUCK);
}

/*
 * @routine C2:6ECB EnemyPhantomBlendOn
 * WHAT IT DOES: Makes the second layer, which shows the boss, see-through: it leaves the main screen for the sub screen,
 * and the first layer gets its colours added. The map's own settings stay noted in g.
 */
void EnemyPhantomBlendOn(Actor *a)
{
    (void)a;
    picture.main = (u8)(g.map_main_screens & ~SHOW_2);
    picture.sub = g.map_sub_screens | SHOW_2;
    video_sums(g.map_colour_sums | SHOW_1);
}

/*
 * @routine C2:6EEB EnemyPhantomBlendOff
 * WHAT IT DOES: Puts the layers back as the map has them.
 */
void EnemyPhantomBlendOff(Actor *a)
{
    (void)a;
    picture.main = g.map_main_screens;
    picture.sub = g.map_sub_screens;
    video_sums(g.map_colour_sums);
}

/* Brings lists of colours slowly into sets 6 and 7, and notes in g.colour_row_palettes what counts as loaded there. */
static void change_shape_colours(u8 shape_noted, u8 second_noted, int shape, int second)
{
    enum { FADE_STEPS = 54 };

    g.colour_row_palettes[SHAPE_ROW] = shape_noted;
    g.colour_row_palettes[SECOND_ROW] = second_noted;
    EffectFadeStart(FADE_STEPS, shape, SHAPE_ROW);
    EffectFadeStart(FADE_STEPS, second, SECOND_ROW);
}

/*
 * @routine C2:6F05 EnemyPhantomColoursAway
 * WHAT IT DOES: Takes the colours of sets 6 and 7 away slowly.
 */
void EnemyPhantomColoursAway(Actor *a)
{
    (void)a;
    change_shape_colours(0, 0, 0, 0);
}

/*
 * @routine C2:6F2E EnemyPhantomColoursOther
 * WHAT IT DOES: Gives the boss the colours and the tiles of its other shape.
 * HOW: A slip of the original: for set 7 it notes list 0x44, though 0x3F is brought in, so that loading the noted colours
 * again gives others.
 */
void EnemyPhantomColoursOther(Actor *a)
{
    (void)a;
    EffectColorsSet(0x44, PART_SET);
    change_shape_colours(0x44, 0x44, 0x44, 0x3F);
    ActorTilesLoad(0x25);
}

/*
 * @routine C2:6F68 EnemyPhantomColoursFirst
 * WHAT IT DOES: Gives the boss the colours of its first shape.
 */
void EnemyPhantomColoursFirst(Actor *a)
{
    (void)a;
    EffectColorsSet(0x3C, PART_SET);
    change_shape_colours(0x42, 0x3F, 0x42, 0x3F);
}

/*
 * @routine C2:7041 EnemyPhantomColourStepAll
 * WHAT IT DOES: The next of the four steps of the colours in sets 6, 7 and 13.
 */
static void EnemyPhantomColourStepAll(PhantomPartOwn *own)
{
    EffectColorsSet(data.phantom_colours_line_6[own->colour_step], SHAPE_ROW);
    EffectColorsSet(data.phantom_colours_line_7[own->colour_step], SECOND_ROW);
    EffectColorsSet(data.phantom_colours_line_13[own->colour_step], PART_SET);
    own->colour_step = (own->colour_step + 1) % 4;
}

/*
 * @routine C2:7081 EnemyPhantomColourStepBoss
 * WHAT IT DOES: The next of the four steps of the colours in set 13 alone.
 */
static void EnemyPhantomColourStepBoss(PhantomPartOwn *own)
{
    EffectColorsSet(data.phantom_colours_boss[own->colour_step], PART_SET);
    own->colour_step = (own->colour_step + 1) % 4;
}

/*
 * @routine C2:701A EnemyPhantomPartColours
 * WHAT IT DOES: In every other frame gives the boss and the part the next colours of their run: three sets, or while the boss
 * changes its shape and while the part has gone only the last. Not while the boss has no picture.
 */
static void EnemyPhantomPartColours(Actor *a)
{
    if (a->boss.frames % 2 == 0 || a->boss.owner->boss.animation == 0)
        return;
    switch (a->boss.animation) {
    case ANIMATION_FIRST:
    case ANIMATION_SECOND:
        EnemyPhantomColourStepAll(phantom_part_own(a));
        break;
    case ANIMATION_CHANGING:
    case ANIMATION_GONE:
        EnemyPhantomColourStepBoss(phantom_part_own(a));
        break;
    }
}

/*
 * @routine C2:7003 EnemyPhantomPartPicture
 * WHAT IT DOES: Gives the part the animation that goes with the boss's step, once whenever it is another one.
 */
static void EnemyPhantomPartPicture(Actor *a)
{
    PhantomPartOwn *own = phantom_part_own(a);
    u16 animation = data.phantom_part_animations[a->boss.owner->boss.step];

    if (animation == own->animation_seen)
        return;
    own->animation_seen = animation;
    ActorSetAnimation(a, animation);
}

/*
 * @routine C2:6FC3 EnemyPhantomPartFollow
 * WHAT IT DOES: The part stays where the boss is and shows what goes with him, until he is beaten.
 */
static void EnemyPhantomPartFollow(Actor *a)
{
    const Boss *boss = &a->boss.owner->boss;

    if (boss->state >= BOSS_ENDS) {
        a->boss.state = PART_WAITS_FOR_END;
        return;
    }
    set_whole(&a->boss.place_x, whole(boss->place_x));
    set_whole(&a->boss.place_y, whole(boss->place_y));
    EnemyPhantomPartPicture(a);
    EnemyPhantomPartColours(a);
}

/*
 * @routine C2:6FAC EnemyPhantomPartStart
 * WHAT IT DOES: Brings the part into play.
 */
static void EnemyPhantomPartStart(Actor *a)
{
    a->boss.state = PART_FOLLOWS;
    ActorSetAnimation(a, ANIMATION_FIRST);
    boss_show(a, true);
    *phantom_part_own(a) = (PhantomPartOwn){ 0 };
    EnemyPhantomPartFollow(a);
}

/*
 * @routine C2:6FE9 EnemyPhantomPartEndWait
 * WHAT IT DOES: The part keeps its picture until the boss bursts.
 */
static void EnemyPhantomPartEndWait(Actor *a)
{
    if (a->boss.owner->boss.state < BOSS_GONE)
        return;
    ActorSetAnimation(a, ANIMATION_GONE);
    a->boss.state = PART_ENDS;
}

/*
 * @routine C2:6F9C EnemyPhantomPartUpdate
 * @routine C2:7001 EnemyPhantomPartEnd
 * WHAT IT DOES: Runs the part that goes with the boss; true when it may go.
 */
static bool EnemyPhantomPartUpdate(Actor *a)
{
    switch (a->boss.state) {
    case PART_START:
        EnemyPhantomPartStart(a);
        return false;
    case PART_FOLLOWS:
        EnemyPhantomPartFollow(a);
        return false;
    case PART_WAITS_FOR_END:
        EnemyPhantomPartEndWait(a);
        return false;
    default:                    /* PART_ENDS */
        return true;
    }
}

/*
 * @routine C2:6DE7 EnemyPhantomStart
 * WHAT IT DOES: Start of the boss: makes the part that goes with it.
 * HOW: An actor is always free for it: the boss has its map to itself. The original cleared the mode in the part's record
 * and not in the boss's; his is 0 all the same, as every record is when a map starts.
 */
void EnemyPhantomStart(Actor *a)
{
    ActorMake(EnemyPhantomPartUpdate, 0x2909)->boss.owner = a;
}
