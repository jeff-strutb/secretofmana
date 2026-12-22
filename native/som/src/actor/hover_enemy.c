/* hover_enemy.c: the boss that hovers: its start, its choice of moves and attacks, its bobbing flight. */
#include "actor/hover_enemy.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/actor_move.h"
#include "actor/nearest_slip.h"
#include "data/data.h"
#include "sprite/script_run.h"

/* boss.variant: from where it comes at a character */
enum { FROM_SIDE, FROM_ABOVE, STRAIGHT };

enum { MIDDLE_HEIGHT = 0x60, BOB_STEP = 8, BOB_HEIGHT = 16, SPEED = 2, FAR_DOTS = 48 };

static const u8 *script_of(const u16le *links, int entry)
{
    return data_at(SET_ENEMY_SCRIPTS, links[entry]);
}

static const Actor *its_hero(const Actor *a)
{
    return &g.actors[a->boss.nearest_hero];
}

/* How far two places are apart along one axis. */
static u16 apart(s16 here, s16 there)
{
    s16 way = (s16)(here - there);

    return (u16)(way < 0 ? -way : way);
}

static u16 apart_across(const Actor *a) { return apart(whole(a->boss.place_x), its_hero(a)->x); }
static u16 apart_down(const Actor *a) { return apart(whole(a->boss.place_y), its_hero(a)->y); }

/*
 * @routine C2:8AFC HoverStart
 * WHAT IT DOES: Start of the hovering boss: sets its height and makes its two loose parts.
 * HOW: Without a free actor a part is missing; the original then wrote its owner over two variables of the map.
 */
void HoverStart(Actor *a)
{
    Actor *part;

    set_whole(&a->boss.altitude, MIDDLE_HEIGHT);
    hover_own(a)->bob_angle = 0;
    a->boss.mode = 0;
    a->boss.feet = 32;

    part = ActorMake(HoverBodyUpdate, 0x3901);
    if (part != NULL)
        part->boss.owner = a;
    part = ActorMake(HoverShadowUpdate, 0x2909);
    if (part != NULL)
        part->boss.owner = a;
}

/*
 * @routine C2:8BF7 HoverTurnToHero
 * WHAT IT DOES: Finds which side of its character the boss is on, 1 for at his place or right of it, 0 for left, and notes
 * it in boss.mode. True when it has changed, so that the boss must turn.
 */
static bool must_turn(Actor *a)
{
    s16 way = (s16)(whole(a->boss.place_x) - its_hero(a)->x);
    u16 side = way < 0 ? 0 : 1;

    if (side == a->boss.mode)
        return false;
    a->boss.mode = side;
    return true;
}

/* What the second variant takes for its own place across when the third character is out of play: it reads his record (see
   nearest_slip.h). There lie the upper half of the place of his list of frames, which in the original's data are 512
   bytes long, one for each shape of a hero, and the number of the player who leads him. */
static s16 misread_across(void)
{
    enum { FIRST_LIST = 0x20, LIST_STEP = 2, HERO_SHAPES = 8 };
    const Actor *third = &g.actors[HEROES - 1];
    int upper_half = 0;

    for (int shape = 0; shape < HERO_SHAPES; shape++)
        if (third->frame_list == (const FrameEntry *)data_at(SET_OBJECT_ANIMATIONS, data.shape_frame_lists[shape]))
            upper_half = FIRST_LIST + LIST_STEP * shape;
    return (s16)((third->player == 3 ? 4 : third->player) << 8 | upper_half);      /* the original numbers the players 1, 2 and 4 */
}

/* The move of a boss that stands well: it turns, or does what goes with the character's direction. */
static const u8 *move_when_near(Actor *a)
{
    if (must_turn(a))
        return script_of(data.hover_scripts, HOVER_TURN);
    return script_of(data.hover_near_moves, a->boss.hero_direction);
}

/*
 * @routine C2:8B3F HoverMoveFromSide
 * WHAT IT DOES: The first variant's move: it comes near up and down first, then left and right.
 * HOW: With the third character out of play the original reads his record for the boss's (nearest_slip.h), where the place
 * down is a number far outside every map: it then always is far off.
 */
static const u8 *move_from_side(Actor *a)
{
    if (!boss_notes_nearest(a, ActorFindNearestHero(a)) || apart_down(a) >= 80)
        return script_of(data.hover_scripts, HOVER_FAR);
    if (apart_across(a) >= 32)
        return script_of(data.hover_scripts, HOVER_LINE_UP_ACROSS);
    return move_when_near(a);
}

/*
 * @routine C2:8B85 HoverMoveFromAbove
 * WHAT IT DOES: The second variant's move: the same with the axes changed over.
 * HOW: With the third character out of play the places are read from his record, as in the first variant's: the boss is far
 * off, or, if the character stands near the number that is read for the place across, far above or below him.
 */
static const u8 *move_from_above(Actor *a)
{
    int nearest = ActorFindNearestHero(a);

    if (!boss_notes_nearest(a, nearest))
        return script_of(data.hover_scripts,
                         apart(misread_across(), g.actors[nearest].x) >= 80 ? HOVER_FAR : HOVER_LINE_UP_DOWN);
    if (apart_across(a) >= 80)
        return script_of(data.hover_scripts, HOVER_FAR);
    if (apart_down(a) >= 32)
        return script_of(data.hover_scripts, HOVER_LINE_UP_DOWN);
    return move_when_near(a);
}

/*
 * @routine C2:8BCD HoverMoveStraight
 * WHAT IT DOES: The third variant's move: goes straight at the character. It turns to the one it is after, who is another one
 * if the nearest could not be noted (nearest_slip.h).
 */
static const u8 *move_straight(Actor *a)
{
    int nearest = ActorFindNearestHero(a);
    int steps = ActorDistanceSteps(a, nearest);

    boss_notes_nearest(a, nearest);
    if (steps >= 5)
        return script_of(data.hover_scripts, HOVER_FAR);
    if (steps >= 2)
        return script_of(data.hover_scripts, HOVER_COME_NEAR);
    return move_when_near(a);
}

/*
 * @routine C2:8B31 HoverChooseMove
 * WHAT IT DOES: Picks the boss's next move, towards the nearest character, as its variant does.
 */
const u8 *HoverChooseMove(Actor *a)
{
    switch (a->boss.variant) {
    case FROM_SIDE:
        return move_from_side(a);
    case FROM_ABOVE:
        return move_from_above(a);
    default:
        return move_straight(a);
    }
}

/* True for a character in front of the boss: below it, or below and to a side. */
static bool hero_in_front(const Actor *a)
{
    return a->boss.hero_direction >= 1 && a->boss.hero_direction < 4;
}

/*
 * @routine C2:8C2E HoverAttackFirst
 * WHAT IT DOES: The first variant's attack, within 96 dots of the character: one of two for one in front, else one of
 * three.
 */
static const u8 *attack_first(Actor *a)
{
    if (ActorDistanceSteps(a, a->boss.nearest_hero) >= 6)
        return NULL;
    if (hero_in_front(a))
        return script_of(data.hover_front_attacks, ActorRandom(1));
    return script_of(data.hover_attacks_first, ActorRandom(2));
}

/*
 * @routine C2:8C69 HoverAttackSecond
 * @routine C2:8CB1 HoverAttackThird
 * WHAT IT DOES: The attack of the other two variants, within 64 dots: one of three beside the front, of which each has
 * its own; in front always the same while it flies high, else one of two.
 */
static const u8 *attack_low(Actor *a, const u16le *side_scripts)
{
    if (ActorDistanceSteps(a, a->boss.nearest_hero) >= 4)
        return NULL;
    if (!hero_in_front(a))
        return script_of(side_scripts, ActorRandom(2));
    if ((u16)whole(a->boss.altitude) >= 128)
        return script_of(data.hover_scripts, HOVER_HIGH_ATTACK);
    return script_of(data.hover_front_attacks, ActorRandom(1));
}

/*
 * @routine C2:8C20 HoverChooseAttack
 * WHAT IT DOES: Picks the boss's next attack as its variant does, if a character is near enough.
 */
const u8 *HoverChooseAttack(Actor *a)
{
    ActorLookAtNearestEight(a);
    switch (a->boss.variant) {
    case FROM_SIDE:
        return attack_first(a);
    case FROM_ABOVE:
        return attack_low(a, data.hover_attacks_second);
    default:
        return attack_low(a, data.hover_attacks_third);
    }
}

/*
 * @routine C2:8CFB HoverBob
 * WHAT IT DOES: Makes the boss bob up and down in the air, 16 dots about its middle height.
 */
void HoverBob(Actor *a)
{
    s32 swing;

    hover_own(a)->bob_angle += BOB_STEP;
    swing = ActorSine(hover_own(a)->bob_angle) * BOB_HEIGHT;            /* in 256ths of a dot */
    walk_on_mark_word((u32)swing);          /* can be the last before a script's test */
    a->boss.altitude = (MIDDLE_HEIGHT << 16) + swing * 256;
}

/*
 * @routine C2:8D29 HoverChase
 * WHAT IT DOES: Movement in each frame: gains speed towards the character, up to two dots a frame, bobbing.
 */
void HoverChase(Actor *a)
{
    ActorSpeedUpTowards(a, SPEED, data.hover_speed_gains);
    HoverBob(a);
    ActorMoveFree(a);
}

/* The speed of two dots a frame towards a place along one axis. */
static s16 speed_towards(s16 here, s16 there)
{
    return (u16)here >= (u16)there ? -SPEED : SPEED;
}

/*
 * @routine C2:8D42 HoverAimAcross
 * WHAT IT DOES: Script command: sets the speed left or right towards the character.
 */
void HoverAimAcross(Actor *a)
{
    set_whole(&a->boss.speed_x, speed_towards(whole(a->boss.place_x), its_hero(a)->x));
}

/*
 * @routine C2:8D62 HoverAimDown
 * WHAT IT DOES: Script command: sets the speed up or down towards the character.
 */
void HoverAimDown(Actor *a)
{
    set_whole(&a->boss.speed_y, speed_towards(whole(a->boss.place_y), its_hero(a)->y));
}

/*
 * @routine C2:8D82 HoverDrift
 * WHAT IT DOES: Movement in each frame: goes on at its speed, stopped by walls, bobbing.
 */
void HoverDrift(Actor *a)
{
    HoverBob(a);
    ActorMoveFine(a);
}

/*
 * @routine C2:8D89 HoverFarAcross
 * WHAT IT DOES: Tells whether the boss is still 48 dots or more from its character, left and right.
 */
bool HoverFarAcross(Actor *a)
{
    return apart_across(a) >= FAR_DOTS;
}

/*
 * @routine C2:8DA5 HoverFarDown
 * WHAT IT DOES: The same up and down.
 */
bool HoverFarDown(Actor *a)
{
    return apart_down(a) >= FAR_DOTS;
}

/*
 * @routine C2:8DC1 HoverFarEither
 * WHAT IT DOES: The same along either axis.
 */
bool HoverFarEither(Actor *a)
{
    return HoverFarAcross(a) || HoverFarDown(a);
}
