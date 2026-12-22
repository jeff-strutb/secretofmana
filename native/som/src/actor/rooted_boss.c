/* rooted_boss.c: the boss that comes out of the ground in changing places, grows two arms, throws balls and casts
   spells. */
#include "actor/rooted_boss.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_defeat.h"
#include "actor/actor_math.h"
#include "actor/enemy_script.h"
#include "audio/orders.h"
#include "data/tables.h"
#include "engine/spell_levels.h"
#include "input/controls.h"
#include "menu/actor_values.h"
#include "sprite/script_run.h"

/* The two pieces of the head in boss.pieces, and where they rest, down from the boss's middle. */
enum { HEAD_LOW = 3, HEAD_TOP = 4, LOW_REST = -34, TOP_REST = -63 };

/* Tile of the head's top. */
enum { HEAD_PLAIN = 0x40, HEAD_OPEN = 0x44, HEAD_HURT = 0x80 };

enum {
    ANIMATION_OPENS = 0x72, ANIMATION_GOES_DOWN = 0x73, ANIMATION_COMES_UP = 0x74, ANIMATION_THROWS = 0x76,
    BODY_SIZE = 3,
    WEAPON = 0x1C                       /* its attack values, one entry for each variant */
};

static SpritePiece *head_top(Actor *a) { return &a->boss.pieces.piece[HEAD_TOP]; }
static SpritePiece *head_low(Actor *a) { return &a->boss.pieces.piece[HEAD_LOW]; }

static void show_head(Actor *a, u8 tile)
{
    head_top(a)->look = (u16)((head_top(a)->look & 0xFF00) | tile);
}

static void put_head_at_rest(Actor *a, u8 tile)
{
    head_top(a)->y = TOP_REST;
    head_low(a)->y = LOW_REST;
    show_head(a, tile);
}

static void go_to_state(Actor *a, u16 state)
{
    a->boss.state = state;
    a->boss.frames = 0;
}

static void load_weapon(Actor *a)
{
    StatusActorSetWeapon(a, (u8)(WEAPON + a->boss.variant));
}

/* One frame of the head's fall: each piece gains its speed, then moves by it. */
static void head_falls(Actor *a, int top_gain, int low_gain)
{
    RootedOwn *own = rooted_own(a);

    own->top_speed = (s16)(own->top_speed + top_gain);
    own->low_speed = (s16)(own->low_speed + low_gain);
    own->top_y = (s16)(own->top_y + own->top_speed);
    own->low_y = (s16)(own->low_y + own->low_speed);
    head_top(a)->y = (s8)(own->top_y >> 8);
    head_low(a)->y = (s8)(own->low_y >> 8);
}

/*
 * @routine C2:4974 EnemyRootedKnockHead
 * WHAT IT DOES: The head flies up from where it rests, with the picture for a hit.
 */
static void knock_head(Actor *a)
{
    RootedOwn *own = rooted_own(a);

    go_to_state(a, ROOTED_HEAD_KNOCKED);
    a->boss.animation_runs = 0;                     /* the animation stops, so that the pieces stay as they are made here */
    own->top_speed = -21 * 256;
    own->low_speed = -14 * 256;
    own->top_y = TOP_REST * 256;
    own->low_y = LOW_REST * 256;
    put_head_at_rest(a, HEAD_HURT);
}

/*
 * @routine C2:4965 EnemyRootedCheckBeaten
 * WHAT IT DOES: Knocks the head up if the boss was beaten during an attack; a plain hit does not stop the attack.
 */
static bool check_beaten(Actor *a)
{
    if (!(a->condition & AILMENT_DEAD))
        return false;
    knock_head(a);
    return true;
}

/*
 * @routine C2:496C EnemyRootedCheckHit
 * WHAT IT DOES: Knocks the head up if the boss was hit or beaten.
 */
static bool check_hit(Actor *a)
{
    ActorTakeSecondMark(a);
    if (!ActorWasStruck(a))
        return false;
    knock_head(a);
    return true;
}

/*
 * @routine C2:44D9 EnemyRootedStart
 * WHAT IT DOES: First frame of the boss: it is under the ground.
 */
static void starts(Actor *a)
{
    RootedOwn *own = rooted_own(a);

    own->arms_made = 0;
    own->arms_over = false;
    a->boss.body_size = BODY_SIZE;
    ActorSetAnimation(a, 0);
    a->boss.state = ROOTED_UNDER_GROUND;
    a->boss.burst_offset = (u16)-16;
    a->lift = 16;
    load_weapon(a);
}

/*
 * @routine C2:4517 EnemyRootedComeUp
 * WHAT IT DOES: Once the boss has come out of the ground it stands a moment.
 */
static void comes_up(Actor *a)
{
    RootedOwn *own = rooted_own(a);

    if (a->boss.animation_runs != 0)
        return;
    go_to_state(a, ROOTED_WAITS);
    a->boss.body_size = BODY_SIZE;
    own->arms_seen_to = false;
    own->was_knocked = false;
}

/*
 * @routine C2:454E EnemyRootedWait
 * WHAT IT DOES: After 12 frames the boss looks after its arms, or, when that is done, turns to the nearest character and
 * opens.
 */
static void waits(Actor *a)
{
    int direction;

    if (a->boss.frames < 12)
        return;
    if (!rooted_own(a)->arms_seen_to) {
        a->boss.state = ROOTED_GROWS_ARMS;
        return;
    }
    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    direction = ActorHeroDirection8(a, a->boss.nearest_hero);
    a->boss.look = (u16)((a->boss.look & ~(LOOK_MIRROR_ACROSS | LOOK_MIRROR_DOWN)) | data.rooted_mirrors[direction]);
    a->boss.state = ROOTED_OPENS;
    ActorSetAnimation(a, ANIMATION_OPENS);
}

/* Makes one of the two arms. Its record is free, so there always is one. */
static void make_arm(Actor *a, u16 look, int side, const u16le *place)
{
    Actor *arm;

    rooted_own(a)->arms_made++;
    arm = ActorMake(EnemyArmUpdate, look);
    set_whole(&arm->boss.place_x, (s16)place[0]);
    set_whole(&arm->boss.place_y, (s16)place[1]);
    arm->boss.nearest_hero = (u16)side;
    arm->boss.owner = a;
    arm->hit_points = 1;
}

/* Which entry of the wrong places the second arm gets: the upper eight buttons of the first player, B to right, and the
   shoulder button R of the second. */
static int wrong_place(void)
{
    return (g.pads_held[0] >> 8) + ((g.pads_held[1] & BUTTON_R) ? 256 : 0);
}

/*
 * @routine C2:4596 EnemyRootedGrowArms
 * @routine C2:4628 EnemyRootedArmPlace
 * WHAT IT DOES: Makes the arms that are missing, at two places that go with the variant. The first variant does so only while
 * fewer than two were made; after that it no longer waits for its ball.
 * HOW: The arms are always the second and third enemy. An original mistake: when the first arm has just been made, the
 * variant for the second one's place is not read from the boss but from the players' buttons. With none held the second arm
 * comes where the first variant's belongs, with only the button for right where the second variant's does; with most others it
 * lands far outside the map, so that the boss has a single arm until that one is beaten.
 */
static void grows_arms(Actor *a)
{
    RootedOwn *own = rooted_own(a);

    if (a->boss.variant == 0 && own->arms_made >= 2) {
        own->arms_over = true;
    } else {
        const u16le *places = &data.rooted_arm_places[a->boss.variant * 4];
        const u16le *second = &places[2];

        if (!(g.actors[HEROES + 1].state & 1)) {
            make_arm(a, LOOK_FIRST_SLOTS | LOOK_ANIMATED | LOOK_SOLID | 1, 0, places);
            second = &data.rooted_wrong_arm_places[wrong_place() * 2];
        }
        if (!(g.actors[HEROES + 2].state & 1))
            make_arm(a, LOOK_FIRST_SLOTS | LOOK_ANIMATED | LOOK_SOLID | 0x0100 | 1, 1, second);
    }
    go_to_state(a, ROOTED_WAITS);
    own->arms_seen_to = true;
}

/*
 * @routine C2:4653 EnemyRootedLiftHead
 * WHAT IT DOES: When the boss has opened, its head is high up, from where it falls.
 */
static void opens(Actor *a)
{
    RootedOwn *own = rooted_own(a);

    if (a->boss.animation_runs != 0)
        return;
    go_to_state(a, ROOTED_HEAD_FALLS);
    head_top(a)->y = -96;
    head_low(a)->y = -48;
    own->top_speed = 0;
    own->low_speed = 0;
    own->top_y = -96 * 256;
    own->low_y = -48 * 256;
}

/*
 * @routine C2:4682 EnemyRootedHeadFalls
 * @routine C2:46B4 EnemyRootedHeadFallStep
 * WHAT IT DOES: The head falls into place for six frames, unless it is hit; then the boss stands and picks its attacks.
 */
static void head_comes_down(Actor *a)
{
    if (check_hit(a))
        return;
    if (a->boss.frames == 6) {
        go_to_state(a, ROOTED_RESTS);
        put_head_at_rest(a, HEAD_PLAIN);
        return;
    }
    head_falls(a, 0x02C0, 0x0160);
}

/*
 * @routine C2:46ED EnemyRootedThrow
 * WHAT IT DOES: Throws a ball at the character the boss has picked, in the third frame. When the animation is over the head goes
 * back to rest, and the boss waits for its pause or, if its head was knocked up before, for the ball.
 * HOW: Without a free actor there is no ball; a boss that waits for one then stands until it is hit.
 */
static void throws(Actor *a)
{
    RootedOwn *own = rooted_own(a);
    Actor *ball;

    if (check_beaten(a))
        return;
    if (a->boss.animation_runs == 0) {
        a->boss.state = !own->arms_over && own->was_knocked ? ROOTED_HAS_THROWN : ROOTED_RESTS;
        put_head_at_rest(a, HEAD_PLAIN);
        if (own->arms_over)
            return;
    }
    if (a->boss.frames != 3)
        return;
    load_weapon(a);
    own->ball_burst = false;
    ball = ActorMake(EnemyBallUpdate, LOOK_STORE_TILES | LOOK_HELPER | LOOK_ANIMATED | 1);
    if (ball == NULL)
        return;
    set_whole(&ball->boss.place_x, whole(a->boss.place_x));
    set_whole(&ball->boss.place_y, whole(a->boss.place_y));
    ball->boss.owner = a;
    ball->boss.nearest_hero = a->boss.nearest_hero;
    SoundPlayEffect(0x3D, true, 0);
}

/*
 * @routine C2:478F EnemyRootedHeadSinks
 * WHAT IT DOES: Draws the head in, then the boss goes back into the ground.
 */
static void head_sinks(Actor *a)
{
    head_top(a)->y = (s8)(head_top(a)->y + 2);
    head_low(a)->y = (s8)(head_low(a)->y + 1);
    if (head_top(a)->y >= -40 && head_top(a)->y < 0) {
        a->boss.state = ROOTED_GOES_DOWN;
        ActorSetAnimation(a, ANIMATION_GOES_DOWN);
    }
}

/*
 * @routine C2:47BD EnemyRootedGoDown
 * WHAT IT DOES: Waits until the boss is under the ground, where it stands in nobody's way.
 */
static void goes_down(Actor *a)
{
    if (a->boss.animation_runs != 0)
        return;
    go_to_state(a, ROOTED_UNDER_GROUND);
    a->boss.body_size = 0;
}

/*
 * @routine C2:4812 EnemyRootedPickSpell
 * WHAT IT DOES: Picks a spell and casts it, if there are magic points for it.
 * HOW: With half its hit points or fewer left it is any of the three. With more it is the first or second by chance if
 * something ails the character, else the second or third. An entry of the table has the spell and, in its high byte, whom
 * it is for.
 */
static void pick_spell(Actor *a)
{
    int pick;
    u16 spell;

    if (ActorOwnLoss(a) >= 2) {
        pick = ActorRandom(2);
    } else {
        pick = ActorRandom(1);
        if (g.actors[a->boss.nearest_hero].condition == 0)
            pick++;
    }
    spell = data.rooted_spells[pick];
    EnemyPrepareSpell(a, spell & 0xFF, (SpellWhom)(spell >> 8));
    if (MagicSpellCast(a))
        ActorCastSpellNow(a);
}

/*
 * @routine C2:4865 EnemyRootedSwingHead
 * WHAT IT DOES: One frame of the head's swing while the boss casts: its two pieces go across against each other, and it opens.
 */
static void swing_head(Actor *a)
{
    RootedOwn *own = rooted_own(a);
    int middle = (a->boss.look & LOOK_MIRROR_ACROSS) ? 12 : 20;
    s32 low = ActorSine(own->swing) * 3;
    s32 top = ActorSine(own->swing + 0x200) * 2;

    walk_on_mark_word((u32)top);                    /* the original's last product, which a script may see */
    head_top(a)->x = (s8)((top >> 8) - middle);
    head_low(a)->x = (s8)((low >> 8) - 8);
    own->swing = (u16)(own->swing + 0x40);
    if ((a->boss.frames & 3) == 0)
        show_head(a, HEAD_OPEN);
}

/*
 * @routine C2:47D2 EnemyRootedCast
 * WHAT IT DOES: Swings the head for 24 frames and casts a spell at the end; then the head is back where it was across.
 */
static void casts(Actor *a)
{
    RootedOwn *own = rooted_own(a);

    if (check_beaten(a))
        return;
    if (a->boss.frames < 24) {
        swing_head(a);
        return;
    }
    pick_spell(a);
    go_to_state(a, ROOTED_RESTS);
    head_top(a)->x = own->top_x;
    head_low(a)->x = own->low_x;
    show_head(a, HEAD_PLAIN);
}

/*
 * @routine C2:48F1 EnemyRootedHeadKnocked
 * @routine C2:492C EnemyRootedHeadKnockStep
 * WHAT IT DOES: The head flies up from a hit and falls back; then the boss draws it in and goes into the ground, or, if it is
 * beaten, its end begins.
 */
static void head_is_knocked(Actor *a)
{
    if (head_top(a)->y < TOP_REST + 1) {
        head_falls(a, 0x0600, 0x0400);
        return;
    }
    go_to_state(a, (a->condition & AILMENT_DEAD) ? ROOTED_ENDS : ROOTED_HEAD_SINKS);
    rooted_own(a)->was_knocked = true;
    put_head_at_rest(a, HEAD_PLAIN);
}

/*
 * @routine C2:49AF EnemyRootedNewPlace
 * WHAT IT DOES: After 24 frames under the ground the boss comes up in one of 12 places that go with its variant.
 */
static void is_under_ground(Actor *a)
{
    const u16le *place;

    if (a->boss.frames != 24)
        return;
    a->boss.state = ROOTED_COMES_UP;
    ActorSetAnimation(a, ANIMATION_COMES_UP);
    place = &data.rooted_places[(a->boss.variant * 16 + ActorRandom(11)) * 2];
    set_whole(&a->boss.place_x, (s16)place[0]);
    set_whole(&a->boss.place_y, (s16)place[1]);
}

/*
 * @routine C2:4A63 EnemyRootedRest
 * WHAT IT DOES: The boss stands until its pause is over, then casts or throws at the nearest character. Only the second variant
 * casts, one time in three, when he is six steps of 16 dots away or more.
 */
static void rests(Actor *a)
{
    RootedOwn *own = rooted_own(a);

    if (check_hit(a) || a->boss.rested < a->boss.pause)
        return;
    ActorSetAttackWait(a);
    a->boss.rested = 0;
    a->boss.frames = 0;
    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    if (a->boss.variant != 0 && ActorDistanceSteps(a, a->boss.nearest_hero) >= 6 && ActorRandom(2) == 0) {
        a->boss.state = ROOTED_CASTS;
        own->swing = 0;
        own->top_x = head_top(a)->x;
        own->low_x = head_low(a)->x;
        show_head(a, HEAD_OPEN);
        return;
    }
    a->boss.state = ROOTED_THROWS;
    ActorSetAnimation(a, ANIMATION_THROWS);
}

/*
 * @routine C2:4AD6 EnemyRootedWatchBall
 * WHAT IT DOES: Waits until the ball has burst, then draws the head in.
 */
static void watches_ball(Actor *a)
{
    if (!check_hit(a) && rooted_own(a)->ball_burst)
        a->boss.state = ROOTED_HEAD_SINKS;
}

/*
 * @routine C2:4AEA EnemyRootedEnd
 * WHAT IT DOES: The last of the boss's end. The common end has started its event already; it is started a second time here,
 * even if it has none, which is event 0.
 */
static bool vanishes(Actor *a)
{
    if (!EnemyDefeatVanish(a))
        return false;
    EnemyStartEvent(a->boss.end_event);
    return true;
}

/*
 * @routine C2:44A8 EnemyRootedUpdate
 * WHAT IT DOES: Runs the boss's state for this frame.
 */
bool EnemyRootedUpdate(Actor *a)
{
    switch (a->boss.state) {
    case ROOTED_STARTS:         starts(a); break;
    case ROOTED_COMES_UP:       comes_up(a); break;
    case ROOTED_WAITS:          waits(a); break;
    case ROOTED_GROWS_ARMS:     grows_arms(a); break;
    case ROOTED_OPENS:          opens(a); break;
    case ROOTED_HEAD_FALLS:     head_comes_down(a); break;
    case ROOTED_THROWS:         throws(a); break;
    case ROOTED_HEAD_SINKS:     head_sinks(a); break;
    case ROOTED_GOES_DOWN:      goes_down(a); break;
    case ROOTED_CASTS:          casts(a); break;
    case ROOTED_HEAD_KNOCKED:   head_is_knocked(a); break;
    case ROOTED_UNDER_GROUND:   is_under_ground(a); break;
    case ROOTED_RESTS:          rests(a); break;
    case ROOTED_HAS_THROWN:     watches_ball(a); break;
    case ROOTED_ENDS:           return EnemyDefeatBegin(a);
    case ROOTED_SPARKS:         return EnemyDefeatSparks(a);
    case ROOTED_VANISHES:       return vanishes(a);
    }
    return false;
}
