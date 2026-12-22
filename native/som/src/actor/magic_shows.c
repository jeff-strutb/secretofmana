/* magic_shows.c: the states of the actors that show a boss's spells: strike, bolt, shimmer, plain, colours, pull, hold, drop. */
#include "actor/magic_common.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/actor_strikes.h"
#include "actor/boss_scripts.h"
#include "actor/color_sets.h"
#include "actor/enemy_script.h"
#include "actor/wall_enemy.h"
#include "menu/battle_messages.h"

enum { SPELL_SET = 15, FOR_ALL = 4 };       /* its colours; the aim at all three characters */

/* ---- strike ---- */

/*
 * @routine C2:9A3F MagicStrikeBegin
 * WHAT IT DOES: Second state of the plain and the colour spells: when the sign is over, shows the spell on its target.
 */
void MagicStrikeBegin(Actor *a)
{
    if (a->boss.animation_runs != 0)
        return;
    a->boss.state++;
    MagicFirstTarget(a);
}

/*
 * @routine C2:9A54 MagicStrikeShow
 * WHAT IT DOES: Third state of a plain spell: holds the target until the picture is over, then takes effect and goes on to the
 * next.
 */
bool MagicStrikeShow(Actor *a)
{
    MagicTargetHold(a);
    if (a->boss.animation_runs != 0)
        return false;
    MagicTargetHit(a);
    return MagicNextTarget(a);
}

/* ---- bolt ---- */

/*
 * @routine C2:9C20 MagicBoltMove
 * WHAT IT DOES: Movement each frame of the bolt, in a straight line.
 */
static void MagicBoltMove(Actor *a)
{
    a->boss.place_x += a->boss.speed_x;
    a->boss.place_y += a->boss.speed_y;
}

/* A speed of 32 bits, the low word first. */
static s32 speed_at(const u16le *words)
{
    return (s32)((u32)words[1] << 16 | words[0]);
}

/*
 * @routine C2:9AF7 MagicBoltAim
 * WHAT IT DOES: Aims the bolt at its target, in one of sixteen directions: speed, picture and the way the picture is turned.
 */
static void aim_bolt(Actor *a)
{
    int direction = ActorHeroDirection256(a, magic_own(a)->aim) / 16;

    a->boss.speed_x = speed_at(&data.bolt_speeds[direction * 4]);
    a->boss.speed_y = speed_at(&data.bolt_speeds[direction * 4 + 2]);
    a->boss.look = (u16)((a->boss.look & ~(LOOK_MIRROR_ACROSS | LOOK_MIRROR_DOWN)) | data.bolt_mirrors[direction]);
    ActorSetAnimation(a, data.bolt_animations[direction]);
    a->boss.move_routine = MagicBoltMove;
    a->boss.frames = 0;
    MagicHitSound(a);
}

/*
 * @routine C2:9AE5 MagicBoltBegin
 * WHAT IT DOES: Second state of a flying spell: when the sign is over, sends the bolt off.
 */
void MagicBoltBegin(Actor *a)
{
    if (a->boss.animation_runs != 0)
        return;
    a->boss.state++;
    a->plane = 0;
    aim_bolt(a);
}

enum { BOLT_FRAMES = 0x24 };

/* A slip of the original. When the bolt meets a character whom its caster has just hit already, the frames were not read from the
   bolt's record but from the variables whose place is that number and the character's: for the first one the place in video
   memory of the map's turning pictures, which a flight to a goal shares for its heading, for the second its high half, for the
   third which colours the map's objects use. Any place in video memory is a large number and ends the bolt; the high half of a
   heading is not. */
static bool wrong_count_ends(int hero)
{
    if (hero == 2)
        return g.object_palettes_swapped;
    return g.pictures_turned || (hero == 0 && g.flight_goal_heading >= BOLT_FRAMES);
}

/*
 * @routine C2:9C47 MagicBoltFly
 * WHAT IT DOES: Third state of a flying spell: it ends when it touches a character, or after 36 frames.
 */
bool MagicBoltFly(Actor *a)
{
    switch (ActorOwnerHitsHero(a)) {
    case TOUCH_NONE:
        return a->boss.frames >= BOLT_FRAMES;
    case TOUCH_NOTED:
        return wrong_count_ends(EnemyFindStruckHero(a));
    case TOUCH_NEW:
        break;
    }
    return true;
}

/* ---- shimmer ---- */

/*
 * @routine C2:9C93 MagicShimmerColours
 * WHAT IT DOES: Makes the colours of the spell's set run round, one place every second frame.
 */
static void MagicShimmerColours(Actor *a)
{
    if (++magic_own(a)->colour_count % 2 == 0)
        EffectColoursTurn(SPELL_SET, 1, 15);
}

/* The next state at once, with the picture on the first target. */
static void begin_at_once(Actor *a)
{
    a->boss.state++;
    magic_own(a)->colour_count = 0;
    a->screen_y = 0;
    MagicFirstTarget(a);
}

/*
 * @routine C2:9C55 MagicShimmerBegin
 * WHAT IT DOES: Second state of the short spell: shows it on the first target at once.
 */
void MagicShimmerBegin(Actor *a)
{
    begin_at_once(a);
}

/*
 * @routine C2:9C74 MagicShimmerShow
 * WHAT IT DOES: Third state of the short spell: after 12 frames it takes effect and goes on to the next target. From the second
 * target on the colours run, and the picture stays where it was put.
 */
bool MagicShimmerShow(Actor *a)
{
    enum { TIME = 12 };

    MagicTargetHold(a);
    if (a->boss.frames < TIME)
        return false;
    MagicTargetHit(a);
    a->boss.move_routine = MagicShimmerColours;
    magic_own(a)->colour_count = 0;
    return MagicNextTarget(a);
}

/* ---- plain ---- */

/*
 * @routine C2:9CCE MagicPlainReact
 * @routine C2:9CFA MagicPlainHold
 * @routine C2:9D38 MagicPlainHit
 * WHAT IT DOES: Does the same to the spell's target or, when it is aimed at all, to each character, in play or not.
 */
static void for_each_target(Actor *a, void (*work)(Actor *))
{
    MagicShowOwn *own = magic_own(a);

    if (own->aim < FOR_ALL) {
        work(a);
        return;
    }
    for (int hero = 0; hero < HEROES; hero++) {
        own->target = &g.actors[hero];
        work(a);
    }
}

/*
 * @routine C2:9CB6 MagicPlainBegin
 * WHAT IT DOES: Second state of the spell without a picture: when the sign is over, the targets react.
 */
void MagicPlainBegin(Actor *a)
{
    enum { ANIMATION_EMPTY = 0 };

    if (a->boss.animation_runs != 0)
        return;
    a->boss.state++;
    a->boss.frames = 0;
    ActorSetAnimation(a, ANIMATION_EMPTY);
    for_each_target(a, MagicTargetReact);
}

/*
 * @routine C2:9D26 MagicPlainShow
 * WHAT IT DOES: Third state of the spell without a picture: holds the targets, takes effect after three frames and is over.
 */
bool MagicPlainShow(Actor *a)
{
    enum { TIME = 3 };

    for_each_target(a, MagicTargetHold);
    if (a->boss.frames < TIME)
        return false;
    for_each_target(a, MagicTargetHit);
    return true;
}

/* ---- colours ---- */

/*
 * @routine C2:9D64 MagicColourShow
 * WHAT IT DOES: Third state of the colour spell: until the picture is over it takes other colours every frame, three lists in
 * turn: the one before its own, its own, and the one after. Then it takes effect and goes on to the next target.
 */
bool MagicColourShow(Actor *a)
{
    MagicShowOwn *own = magic_own(a);

    MagicTargetHold(a);
    if (a->boss.animation_runs == 0) {
        MagicTargetHit(a);
        return MagicNextTarget(a);
    }
    own->colours_now++;
    if (own->colours_now >= own->first_colours + 2)
        own->colours_now = (u8)(own->first_colours - 1);
    EffectColorsSet(own->colours_now, SPELL_SET);
    return false;
}

/* ---- pull ---- */

enum { BESIDE = 80, BELOW = 40 };           /* where the target is dragged to, from the caster */

/*
 * @routine C2:9D93 MagicPullStart
 * WHAT IT DOES: First state of the dragging spell: shows the sign at the caster, without the spell's text, and takes from the
 * caster the side it drags to. The wall alone has this spell.
 */
void MagicPullStart(Actor *a)
{
    magic_own(a)->to_right = wall_own(a->boss.owner)->pulls_right;
    a->boss.look &= (u16)~LOOK_STORE_TILES;
    MagicSignAlone(a);
}

/*
 * @routine C2:9DC6 MagicPullBegin
 * WHAT IT DOES: Second state of the dragging spell: shows it on the target at once.
 */
void MagicPullBegin(Actor *a)
{
    begin_at_once(a);
}

/*
 * @routine C2:9E6F MagicPullStep
 * WHAT IT DOES: Moves the dragged character four dots toward the place beside the caster.
 */
static void pull_step(Actor *a)
{
    const Actor *caster = a->boss.owner;
    Actor *target = magic_own(a)->target;
    int beside = whole(caster->boss.place_x) + (magic_own(a)->to_right ? BESIDE : -BESIDE);
    AimVector way = ActorAimVector(target->x, target->y, beside, whole(caster->boss.place_y) + BELOW);

    target->x += whole(way.step_x * 4);
    target->y += whole(way.step_y * 4);
}

/* Whether he is where the spell wants him, or on the way there past the caster's line. */
static bool pulled_there(Actor *a)
{
    const Actor *caster = a->boss.owner;
    const Actor *target = magic_own(a)->target;
    u16 across = (u16)whole(caster->boss.place_x);

    if ((u16)(target->y - BELOW) < (u16)whole(caster->boss.place_y))
        return true;
    if (magic_own(a)->to_right)
        return (u16)(target->x - BESIDE) >= across;
    return (u16)(target->x + BESIDE) < across;
}

/*
 * @routine C2:9DDF MagicPullDrag
 * WHAT IT DOES: Third state of the dragging spell: drags the target until it is beside the caster, or for a second.
 */
void MagicPullDrag(Actor *a)
{
    enum { MOST_FRAMES = 60, ANIMATION_LET_GO = 0x124 };

    MagicTargetHold(a);
    pull_step(a);
    if (a->boss.frames < MOST_FRAMES && !pulled_there(a))
        return;
    ActorSetAnimation(a, ANIMATION_LET_GO);
    a->boss.state++;
    MagicTargetDragged(a);
}

/*
 * @routine C2:9E44 MagicPullEnd
 * WHAT IT DOES: Last state of the dragging spell: holds the target until the last picture is over, then takes effect.
 */
bool MagicPullEnd(Actor *a)
{
    if (a->boss.animation_runs != 0) {
        MagicTargetHold(a);
        return false;
    }
    MagicTargetHit(a);
    return true;
}

/* ---- hold ---- */

/*
 * @routine C2:9EDA MagicHoldStart
 * WHAT IT DOES: First state of the holding spell: shows the spell's text and its sign at the caster.
 */
void MagicHoldStart(Actor *a)
{
    a->boss.look &= (u16)~LOOK_STORE_TILES;
    MagicCastSign(a);
}

/*
 * @routine C2:9F0D MagicHoldBegin
 * WHAT IT DOES: Second state of the holding spell: shows it on the first target at once.
 */
void MagicHoldBegin(Actor *a)
{
    begin_at_once(a);
}

/*
 * @routine C2:9F26 MagicHoldShow
 * WHAT IT DOES: Third state of the holding spell: holds the target until the picture is over, then takes effect and goes on to
 * the next.
 */
bool MagicHoldShow(Actor *a)
{
    return MagicStrikeShow(a);
}

/* ---- drop ---- */

enum { ORDER_SHAKE = 0x8B, ORDER_SHAKE_ENDS = 0x8A };

/*
 * @routine C2:9F3C MagicDropStart
 * WHAT IT DOES: First state of the falling spell: shows its text, shakes the screen and lets it begin to fall from high up.
 */
void MagicDropStart(Actor *a)
{
    enum { ANIMATION_FALLS = 0x126, HEIGHT = 0x200, LAST_LINE = 0x07FF };

    TextSayEnemyAttack(magic_own(a)->spell);
    ActorSetAnimation(a, ANIMATION_FALLS);
    a->boss.state++;
    set_whole(&a->boss.altitude, HEIGHT);
    a->screen_y = LAST_LINE;
    a->boss.look &= (u16)~LOOK_STORE_TILES;
    a->boss.flags = ACTOR_FALLS;
    boss_show(a, true);
    a->plane = 1;
    MagicHitSound(a);
    ActorAskForMessage(ORDER_SHAKE, 0);
}

/*
 * @routine C2:9F85 MagicDropFall
 * WHAT IT DOES: Second state of the falling spell: falls on the target, who reacts and is held.
 */
void MagicDropFall(Actor *a)
{
    enum { ANIMATION_LANDS = 0x127 };

    if (whole(a->boss.altitude) == 0) {
        a->boss.state++;
        ActorSetAnimation(a, ANIMATION_LANDS);
    }
    MagicTargetReact(a);
    MagicTargetHold(a);
    MagicMoveOnTarget(a);
}

/*
 * @routine C2:9FA0 MagicDropLand
 * WHAT IT DOES: Last state of the falling spell: when the last picture is over it takes effect, and the screen shakes no more.
 */
bool MagicDropLand(Actor *a)
{
    if (a->boss.animation_runs == 0) {
        MagicTargetHit(a);
        ActorAskForMessage(ORDER_SHAKE_ENDS, 0);
        return true;
    }
    MagicTargetReact(a);
    MagicTargetHold(a);
    MagicMoveOnTarget(a);
    return false;
}
