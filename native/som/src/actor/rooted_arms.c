/* rooted_arms.c: the arms of the boss that comes out of the ground: they grow piece by piece towards a character. */
#include "actor/rooted_boss.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_math.h"
#include "actor/actor_tiles.h"
#include "actor/enemy_script.h"
#include "data/tables.h"
#include "menu/actor_values.h"
#include "menu/record_setup.h"

/* The states of the arm. */
enum {
    ARM_STARTS, ARM_COMES_UP, ARM_GOES_UNDER, ARM_UNDER_GROUND, ARM_GROWS, ARM_STRETCHED, ARM_SHRINKS, ARM_HURT, ARM_WAITS,
    ARM_FALLS_APART
};

enum {
    KIND = 0x67,                        /* the enemy whose numbers it fights with */
    WEAPON = 0x1E,
    BODY_SIZE = 2,
    LONGEST = 12,
    PUFF_FRAMES = 7,
    PUFF_TILE = 0x0A,
    ANIMATION_COMES_UP = 0x77, ANIMATION_GOES_UNDER = 0x78,
    PIECE_ACROSS = 0x4000, PIECE_DOWN = 0x8000, /* mirror bits of a piece */
    PIECE_LOOK = 0x1C00,
    PIECE_DOTS = 16
};

static void go_to_state(Actor *a, u16 state)
{
    a->boss.state = state;
    a->boss.frames = 0;
}

static void change_tile(SpritePiece *piece, u8 tile)
{
    piece->look = (u16)((piece->look & 0xFF00) | tile);
}

/*
 * @routine C2:4DB9 EnemyArmCheckHit
 * WHAT IT DOES: The arm goes to its state for a hit when the one looked at was hit, or when the boss ends.
 */
static bool check_hit(Actor *a, Actor *looked_at, bool boss_ends)
{
    ActorTakeSecondMark(looked_at);
    if (!ActorWasStruck(looked_at) && !boss_ends)
        return false;
    go_to_state(a, ARM_HURT);
    return true;
}

static bool boss_ends(const Actor *a)
{
    return a->boss.owner->boss.state == ROOTED_SPARKS;
}

/*
 * @routine C2:4B27 EnemyArmStart
 * WHAT IT DOES: First frame of an arm: puts its record in order; it is still under the ground.
 */
static void starts(Actor *a)
{
    a->state = 1;
    a->effect_done = 0;
    a->boss.feet = 0;
    a->screen_y = whole(a->boss.place_y);
    a->boss.state = ARM_UNDER_GROUND;
    ActorSetAnimation(a, 0);
    a->boss.body_size = BODY_SIZE;
    a->body_list_made[0].tile = 0;
    a->body_list_made[0].look = 0x30;
    set_whole(&a->boss.altitude, 0);
    set_whole(&a->boss.speed_x, 0);
    set_whole(&a->boss.speed_y, 0);
    a->lift &= 0x00FF;
    a->colour_pace = 0;
    a->height = 0;
    a->has_shadow = false;
    a->facing = 1;
    EnemySetUpRecord(a, KIND);
    StatusActorSetWeapon(a, WEAPON);
}

/*
 * @routine C2:4B7F EnemyArmComeUp
 * @routine C2:4BEC EnemyArmPickHero
 * WHAT IT DOES: When the arm's tip has come out of the ground, it picks the nearest character and begins to grow, upwards.
 */
static void comes_up(Actor *a)
{
    RootedArmOwn *own = rooted_arm_own(a);

    if (a->boss.animation_runs != 0)
        return;
    go_to_state(a, ARM_GROWS);
    a->boss.body_size = BODY_SIZE;
    own->length = 0;
    own->end_x = 0;
    own->end_y = 0;
    own->direction = 6;
    own->goes_under = false;
    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    a->hit_by = 0;
    a->has_hit = 0;
}

/*
 * @routine C2:4BC5 EnemyArmGoUnder
 * WHAT IT DOES: Waits until the arm is back in the ground.
 */
static void goes_under(Actor *a)
{
    if (a->boss.animation_runs != 0)
        return;
    go_to_state(a, ARM_UNDER_GROUND);
    set_whole(&a->boss.speed_x, 0);
    set_whole(&a->boss.speed_y, 0);
    ActorSetAnimation(a, 0);
    a->boss.body_size = 0;
}

/*
 * @routine C2:4BF0 EnemyArmUnderGround
 * WHAT IT DOES: Keeps the arm under the ground for 36 frames, then lets it come up.
 */
static void is_under_ground(Actor *a)
{
    if (a->boss.frames < 36)
        return;
    go_to_state(a, ARM_COMES_UP);
    ActorSetAnimation(a, ANIMATION_COMES_UP);
}

/*
 * @routine C2:4E35 EnemyArmTipToJoint
 * WHAT IT DOES: Gives the old tip the picture of a joint, unless it is the first piece.
 */
static void tip_to_joint(Actor *a)
{
    int length = rooted_arm_own(a)->length;
    SpritePiece *last = &a->boss.pieces.piece[length];

    if (length != 0)
        change_tile(last, data.arm_joint_tiles[(last->look & 0x0F) >> 1]);
}

/*
 * @routine C2:4E4F EnemyArmStepOn
 * WHAT IT DOES: Moves the arm's end on by the length of the last piece, the way that piece is turned.
 */
static void step_on(Actor *a)
{
    RootedArmOwn *own = rooted_arm_own(a);
    u16 look = a->boss.pieces.piece[own->length].look;
    const s16le *step = &data.arm_steps[look & 0x0F];

    own->end_x = (s16)(own->end_x + ((look & PIECE_ACROSS) ? -step[0] : step[0]));
    own->end_y = (s16)(own->end_y + ((look & PIECE_DOWN) ? -step[1] : step[1]));
}

/*
 * @routine C2:4F22 EnemyArmTurn
 * WHAT IT DOES: Turns the arm's direction by one eighth, the shorter way round, towards the wanted one. If that is right behind
 * it, it turns either way by chance.
 */
static int turned_towards(int direction, int wanted)
{
    int apart = (wanted - direction) & 7;
    bool backwards;

    if (apart == 0)
        return direction;
    backwards = apart == 4 ? ActorRandom(1) != 0 : apart > 4;
    return (backwards ? direction - 1 : direction + 1) & 7;
}

/*
 * @routine C2:4E98 EnemyArmAimPiece
 * WHAT IT DOES: Works out the new piece: at the arm's end, turned at most one eighth towards the character.
 */
static SpritePiece aimed_piece(Actor *a)
{
    RootedArmOwn *own = rooted_arm_own(a);
    const Actor *hero = &g.actors[a->boss.nearest_hero];
    int wanted = ActorDirectionOf8((s16)(whole(a->boss.place_x) + own->end_x), (s16)(whole(a->boss.place_y) + own->end_y),
                                   hero->x, hero->y);
    const s16le *corner;
    int x, y;
    u16 look;

    own->direction = (u8)turned_towards(own->direction, wanted);
    look = (u16)(data.arm_tip_mirrors[own->direction] << 8 | data.arm_tip_tile_numbers[own->direction]);
    corner = &data.arm_corners[look & 0x0F];
    x = (look & PIECE_ACROSS) ? -PIECE_DOTS - corner[0] : corner[0];
    y = (look & PIECE_DOWN) ? -PIECE_DOTS - corner[1] : corner[1];
    return (SpritePiece){ (s8)(x + own->end_x), (s8)(y + own->end_y), look | PIECE_LOOK };
}

/*
 * @routine C2:4DDE EnemyArmAddPiece
 * WHAT IT DOES: Adds one piece at the tip, one step nearer to the character. The first piece is mirrored each time, which makes
 * the arm wriggle. Only the middle of the tip hits.
 */
static void add_piece(Actor *a)
{
    RootedArmOwn *own = rooted_arm_own(a);
    PieceList *pieces = &a->boss.pieces;
    SpritePiece tip;

    tip_to_joint(a);
    step_on(a);
    tip = aimed_piece(a);
    pieces->count++;
    pieces->piece[0].look ^= PIECE_ACROSS;
    pieces->piece[own->length + 1] = tip;
    a->strike_box = (Box){ (s8)(tip.x + 8), (s8)(tip.y + 8), 2, 2 };
    own->length++;
}

/*
 * @routine C2:4C0D EnemyArmGrow
 * WHAT IT DOES: Adds a piece to the arm every four frames, up to 12; at full length it does not hit any more.
 */
static void grows(Actor *a)
{
    if (check_hit(a, a, boss_ends(a)) || a->boss.frames != 4)
        return;
    a->boss.frames = 0;
    if (rooted_arm_own(a)->length >= LONGEST) {
        a->strike_box.w = 0;
        a->strike_box.h = 0;
        a->boss.state = ARM_STRETCHED;
        return;
    }
    add_piece(a);
}

/*
 * @routine C2:4C43 EnemyArmStretched
 * WHAT IT DOES: Holds the arm at full length for six frames, then lets it shrink.
 */
static void is_stretched(Actor *a)
{
    if (!check_hit(a, a, boss_ends(a)) && a->boss.frames == 6)
        go_to_state(a, ARM_SHRINKS);
}

/*
 * @routine C2:4C74 EnemyArmShrink
 * WHAT IT DOES: Takes a piece off the arm every four frames; the one before gets the picture of a tip again. When nothing is
 * left the arm goes into the ground if it was hurt, else it waits for the next try.
 */
static void shrinks(Actor *a)
{
    RootedArmOwn *own = rooted_arm_own(a);
    SpritePiece *last;

    if (check_hit(a, a, boss_ends(a)))
        return;
    if (own->length == 0) {
        if (own->goes_under) {
            ActorSetAnimation(a, ANIMATION_GOES_UNDER);
            a->boss.state = ARM_GOES_UNDER;
        } else {
            go_to_state(a, ARM_WAITS);
        }
        return;
    }
    if (a->boss.frames != 4)
        return;
    a->boss.pieces.piece[0].look ^= PIECE_ACROSS;
    own->length--;
    last = &a->boss.pieces.piece[own->length];
    if ((last->look & 0x0F) != 2)
        change_tile(last, data.arm_shrunk_tiles[(last->look & 0x0F) >> 1]);
    a->boss.frames = 0;
    a->boss.pieces.count--;
}

/*
 * @routine C2:4CEF EnemyArmHurt
 * WHAT IT DOES: Waits until a hit is over, then lets the arm shrink and go into the ground; if it was beaten, or its boss ends,
 * it falls apart.
 */
static void is_hurt(Actor *a)
{
    if (!EnemyMayGoOn(a))
        return;
    rooted_arm_own(a)->goes_under = true;
    go_to_state(a, EnemyHasFallen(a) || boss_ends(a) ? ARM_FALLS_APART : ARM_SHRINKS);
}

/* Whether a word of low memory is 15, see waits(). Which one goes by the number of arms made so far; only the scrolls of the
   map, from the twentieth arm on, can be that. */
static bool wrong_word_is_15(int arms_made)
{
    switch (arms_made) {
    case 20: return g.map_scroll_x == 15;
    case 22: return g.map_scroll_y == 15;
    case 24: return g.map_second_scroll_x == 15;
    case 26: return g.map_second_scroll_y == 15;
    case 28: return g.layer_1_shown_x == 15;
    case 30: return g.layer_1_shown_y == 15;
    case 32: return g.layer_2_shown_x == 15;
    case 34: return g.layer_2_shown_y == 15;
    default: return false;
    }
}

/*
 * @routine C2:4D20 EnemyArmWait
 * WHAT IT DOES: Lets the shrunken arm wait 32 frames, then grow anew at the nearest character.
 * HOW: An original mistake: the look for a hit is given the boss, not the arm. So it is a hit on the boss that sends the arm to its
 * state for a hit, and the boss's mark for it is used up here. What is taken for the state of the boss's boss is a word of low
 * memory.
 */
static void waits(Actor *a)
{
    Actor *boss = a->boss.owner;

    if (check_hit(a, boss, wrong_word_is_15(rooted_own(boss)->arms_made)) || a->boss.frames < 32)
        return;
    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    a->boss.state = ARM_COMES_UP;
}

/*
 * @routine C2:4D4C EnemyArmFallApart
 * WHAT IT DOES: Turns all pieces of a beaten arm into the same shrinking puff for seven frames, then the arm goes.
 */
static bool falls_apart(Actor *a)
{
    PieceList *pieces = &a->boss.pieces;
    u16 picture;
    int i;

    if (a->boss.frames >= PUFF_FRAMES) {
        a->state = 0;
        a->effect_done = 0;
        g.fight_over = false;
        return true;
    }
    if (pieces->count == 0)
        return false;
    picture = data.arm_puff_pictures[a->boss.frames];
    ActorAskBlockFirst(picture & 0x01FF);
    for (i = 0; i < pieces->count; i++)
        pieces->piece[i].look = (u16)((picture & 0xFE00) | PUFF_TILE);
    return false;
}

/*
 * @routine C2:4AFB EnemyArmUpdate
 * WHAT IT DOES: Runs one of the boss's two arms.
 */
bool EnemyArmUpdate(Actor *a)
{
    switch (a->boss.state) {
    case ARM_STARTS:        starts(a); break;
    case ARM_COMES_UP:      comes_up(a); break;
    case ARM_GOES_UNDER:    goes_under(a); break;
    case ARM_UNDER_GROUND:  is_under_ground(a); break;
    case ARM_GROWS:         grows(a); break;
    case ARM_STRETCHED:     is_stretched(a); break;
    case ARM_SHRINKS:       shrinks(a); break;
    case ARM_HURT:          is_hurt(a); break;
    case ARM_WAITS:         waits(a); break;
    case ARM_FALLS_APART:   return falls_apart(a);
    }
    return false;
}
