/* wall_enemy.c: the wall that comes down on the characters: the wall itself, its turns with the two eyes and its fall. */
#include "actor/wall_enemy.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_defeat.h"
#include "actor/actor_math.h"
#include "actor/actor_move.h"
#include "actor/magic_shows.h"
#include "engine/spell_levels.h"
#include "engine/spells.h"
#include "menu/actor_values.h"
#include "plus/plus.h"

enum {
    ANIMATION_FALLS = 0x120, ANIMATION_STANDS = 0x121, ANIMATION_TURN = 0x12F,
    BODY_SIZE = 6,
    WEAPON = 0x2E,
    GROUND = 0x118,                     /* the wall is down */
    HALF_A_DOT = 0x8000,
    ANIMATION_SHUTS = 0x122, TOP = 0x60, GOES_UP = 0x8000, READY = 2,   /* only in a "New Game +": WallOwn.blind_turns */
    CRUSH_PUSH = 5
};

/* The two eyes among the actors: the wall is the first enemy of its map, and they are made right after it. */
enum { LEFT_EYE = HEROES + TURN_LEFT_EYE, RIGHT_EYE = HEROES + TURN_RIGHT_EYE };

static bool is_down(const Actor *a)
{
    return (a->condition & AILMENT_DEAD) != 0;
}

/*
 * @routine C2:7DB5 EnemyWallCastOnEye
 * WHAT IT DOES: The wall casts the spell that brings one back on an eye.
 */
static void cast_on_eye(Actor *a, int eye)
{
    a->spell = (u8)MagicReviver();       /* on a beaten eye, to bring it back */
    a->spell_target_count = 1;
    a->spell_spirit = 0;
    a->spell_targets[0] = (u8)(eye + 1);
    a->spell_targets[1] = 0;
    a->spell_targets[2] = 0;
    if (MagicSpellCast(a))
        ActorCastSpellNow(a);
}

/* With one eye down, one time in three the wall brings it back. */
static void look_after_eyes(Actor *a)
{
    int eye;

    if (is_down(&g.actors[LEFT_EYE]))
        eye = LEFT_EYE;
    else if (is_down(&g.actors[RIGHT_EYE]))
        eye = RIGHT_EYE;
    else
        return;
    if (ActorRandom(2) == 0)
        cast_on_eye(a, eye);
}

static bool both_eyes_down(void)
{
    return is_down(&g.actors[LEFT_EYE]) && is_down(&g.actors[RIGHT_EYE]);
}

/* Sends out something at the character the wall is after. */
static void send_out(Actor *a, int kind)
{
    EnemyMakeSpellActor(a, kind, a->boss.nearest_hero, 0, 0);
    StatusActorSetWeapon(a, WEAPON);
}

/*
 * @routine C2:7D5B EnemyWallAttack
 * WHAT IT DOES: Sends something at a character: by chance at the nearest, or at the farthest if he is nearer than 8 steps of
 * 16 dots.
 */
static void attack(Actor *a)
{
    if (ActorRandom(1) != 0) {
        ActorLookAtNearestEight(a);
        send_out(a, 0x1E);
        return;
    }
    a->boss.nearest_hero = (u16)ActorFindFarthestHero(a);
    if (ActorDistanceSteps(a, a->boss.nearest_hero) < 8)
        send_out(a, 0x1C);
    wall_own(a)->pulls_right = !wall_own(a)->pulls_right;       /* also when he was too far off */
}

/* "New Game +": on the third turn without its eyes it starts to fall, and each time it is up again it gets faster. */
static void gets_ready_to_ram(Actor *a)
{
    WallOwn *own = wall_own(a);

    if (own->blind_turns > READY)
        return;
    if (own->blind_turns == READY) {
        a->boss.speed_y = a->boss.speed_y / 2 + HALF_A_DOT;
        ActorSetAnimation(a, ANIMATION_FALLS);
    }
    own->blind_turns++;
}

/*
 * @routine C2:7CAB EnemyWallTurnFirstForm
 * WHAT IT DOES: The first form's own turn: looks after its eyes, and starts to fall on the third turn without any.
 */
static void takes_turn_first_form(Actor *a)
{
    if (!both_eyes_down()) {
        look_after_eyes(a);
        ActorSetAnimation(a, ANIMATION_TURN);
        return;
    }
    if (plus(PLUS_WALL_FACE_UNCRUSHABLE_BARRELS)) {
        gets_ready_to_ram(a);
        return;
    }
    if (++wall_own(a)->blind_turns == 3) {
        ActorSetAnimation(a, ANIMATION_FALLS);
        a->boss.speed_y = HALF_A_DOT;
    }
}

/*
 * @routine C2:7D0B EnemyWallTurnSecondForm
 * WHAT IT DOES: The second form's own turn: looks after its eyes, and attacks by itself once it has none. This form never falls.
 */
static void takes_turn_second_form(Actor *a)
{
    bool blind = both_eyes_down();

    if (!blind)
        look_after_eyes(a);
    ActorSetAnimation(a, ANIMATION_TURN);
    if (blind)
        attack(a);
}

/*
 * @routine C2:7C6D EnemyWallTurnLeft
 * @routine C2:7C85 EnemyWallTurnRight
 * WHAT IT DOES: Tells an eye to act: the left one does one of three things by chance, the right one one of two.
 */
static void orders_eye(Actor *a, WallTurn eye)
{
    WallOwn *own = wall_own(a);

    own->act = (u8)ActorRandom(eye == TURN_LEFT_EYE ? 2 : 1);
    own->order_for = (u8)eye;
    ActorSetAnimation(a, ANIMATION_TURN);
    own->blind_turns = 0;
}

/*
 * @routine C2:7C38 EnemyWallNextTurn
 * @routine C2:7C5F EnemyWallTakeTurn
 * @routine C2:7C9D EnemyWallTurnOwn
 * WHAT IT DOES: Gives the turn to the next of the three, the wall, its left eye and its right eye; one that is beaten is passed
 * over. A beaten wall does nothing.
 */
static void next_turn(Actor *a)
{
    WallOwn *own = wall_own(a);

    if (is_down(a))
        return;
    do {
        own->turn = (u8)((own->turn + 1) % WALL_TURNS);
    } while (is_down(&g.actors[HEROES + own->turn]));

    if (own->turn != TURN_WALL)
        orders_eye(a, (WallTurn)own->turn);
    else if (a->boss.variant == 0)
        takes_turn_first_form(a);
    else
        takes_turn_second_form(a);
}

/*
 * @routine C2:7E39 EnemyWallTouchHeroes
 * WHAT IT DOES: Finds out whether the wall stands on a character, and pushes each such character down.
 */
static bool touches_heroes(Actor *a)
{
    bool touched = false;
    int i;

    for (i = 0; i < HEROES; i++) {
        Actor *hero = &g.actors[i];

        if (hero->state != 1 || hero->effect_done != 0 || !ActorMeetsHero(a, i))
            continue;
        hero->speed_y = CRUSH_PUSH;
        hero->stun = CRUSH_PUSH;
        touched = true;
    }
    return touched;
}

/*
 * @routine C2:7E08 EnemyWallMoveDown
 * WHAT IT DOES: Moves the wall by its speed, unless the ground or a character is in the way.
 */
static void move_down(Actor *a)
{
    a->boss.place_y += a->boss.speed_y;
    if (ActorTouchesWall(a) || touches_heroes(a))
        a->boss.place_y -= a->boss.speed_y;
}

/* Crushes the characters; one who hides in a barrel only in the original. */
static void crushes(void)
{
    for (int i = 0; i < HEROES; i++)
        if (!plus(PLUS_WALL_FACE_UNCRUSHABLE_BARRELS) || !(g.actors[i].condition & AILMENT_BARREL))
            g.actors[i].hit_points = 0;
}

/* "New Game +": it goes down, up again and down again until somebody has beaten it. */
static void rams(Actor *a)
{
    WallOwn *own = wall_own(a);
    const s32 step = own->blind_turns & GOES_UP ? -a->boss.speed_y : a->boss.speed_y;

    a->boss.place_y += step;
    if (ActorTouchesWall(a) || touches_heroes(a)) {
        a->boss.place_y -= step;
        return;
    }
    const int at = (u16)whole(a->boss.place_y);

    if (at < TOP) {
        own->blind_turns = READY;
        return;
    }
    if (at < GROUND)
        return;
    if (at > GROUND) {
        a->boss.speed_y = a->boss.speed_y / 2 + (own->blind_turns & 1 ? HALF_A_DOT : 0);
        own->blind_turns = (u16)(own->blind_turns / 2 | GOES_UP);
        ActorSetAnimation(a, ANIMATION_SHUTS);
    }
    if (!is_down(a))
        crushes();
}

/*
 * @routine C2:7DE7 EnemyWallFall
 * WHAT IT DOES: Moves the falling wall, and crushes all three characters when it is down.
 */
static void falls(Actor *a)
{
    if (a->boss.speed_y == 0)
        return;
    if (plus(PLUS_WALL_FACE_UNCRUSHABLE_BARRELS)) {
        rams(a);
        return;
    }
    move_down(a);
    if ((u16)whole(a->boss.place_y) >= GROUND && !is_down(a))
        crushes();
}

/* A new eye: one hit point until its own values are loaded. */
static Actor *make_eye(Actor *a, ActorTest update)
{
    Actor *eye = ActorMake(update, LOOK_FIRST_SLOTS | LOOK_ANIMATED | 1);

    eye->boss.owner = a;
    eye->boss.variant = a->boss.variant;
    eye->hit_points = 1;
    return eye;
}

/* The picture that goes with an eye. */
static void make_lid(Actor *a, Actor *eye, ActorTest update)
{
    Actor *lid = ActorMake(update, 0x2A29);

    lid->boss.owner = eye;
    lid->boss.variant = a->boss.variant;
    wall_part_own(lid)->wall = a;
}

/*
 * @routine C2:7BAE EnemyWallWait
 * WHAT IT DOES: Waits 60 frames before the wall begins.
 */
static void waits(Actor *a)
{
    if (a->boss.frames < 60)
        return;
    a->boss.state = WALL_WATCHES;
    a->boss.frames = 0;
}

/*
 * @routine C2:7B0F EnemyWallStart
 * WHAT IT DOES: Brings the wall into play and makes its two eyes and the two pictures over them.
 * HOW: It is set up with its map, when there are free actors for all of them.
 */
static void starts(Actor *a)
{
    Actor *left, *right;

    a->boss.state = WALL_WAITS;
    ActorSetAnimation(a, ANIMATION_STANDS);
    *wall_own(a) = (WallOwn){ .turn = TURN_WALL, .order_for = TURN_WALL };
    a->boss.speed_x = 0;
    a->boss.speed_y = 0;
    a->boss.body_size = BODY_SIZE;
    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
    ActorSetAttackWait(a);

    left = make_eye(a, EnemyWallLeftEyeUpdate);
    right = make_eye(a, EnemyWallRightEyeUpdate);
    make_lid(a, left, EnemyWallLeftLidUpdate);
    make_lid(a, right, EnemyWallRightLidUpdate);
    waits(a);
}

/*
 * @routine C2:7BC0 EnemyWallWatch
 * WHAT IT DOES: The wall watches its character until it is time for the next turn, and then takes the nearest as its target. A
 * beaten wall stops and its end begins.
 */
static void watches(Actor *a)
{
    g.fight_over = false;
    if (is_down(a)) {
        a->boss.state = WALL_ENDS;
        a->boss.speed_y = 0;
        return;
    }
    a->boss.hero_direction = (u16)ActorHeroDirection256(a, a->boss.nearest_hero);
    if (a->boss.rested < a->boss.pause)
        return;
    a->boss.state = WALL_ACTS;
    a->boss.rested = 0;
    ActorSetAttackWait(a);
    a->boss.nearest_hero = (u16)ActorFindNearestHero(a);
}

/*
 * @routine C2:7C0C EnemyWallAct
 * WHAT IT DOES: The wall or one of its eyes takes its turn, then the watching goes on.
 */
static void acts(Actor *a)
{
    g.fight_over = false;
    next_turn(a);
    a->boss.state = WALL_WATCHES;
}

/*
 * @routine C2:7C22 EnemyWallEnd
 * WHAT IT DOES: The last of the wall's end.
 */
static bool is_gone(Actor *a)
{
    a->boss.speed_y = 0;
    return EnemyDefeatVanish(a);
}

/*
 * @routine C2:7AF4 EnemyWallUpdate
 * WHAT IT DOES: Runs the wall for this frame: its fall, then its state.
 */
bool EnemyWallUpdate(Actor *a)
{
    falls(a);
    switch (a->boss.state) {
    case WALL_STARTS:   starts(a); break;
    case WALL_WAITS:    waits(a); break;
    case WALL_WATCHES:  watches(a); break;
    case WALL_ACTS:     acts(a); break;
    case WALL_ENDS:     return EnemyDefeatBegin(a);
    case WALL_SPARKS:   return EnemyDefeatSparks(a);
    case WALL_GONE:     return is_gone(a);
    }
    return false;
}
