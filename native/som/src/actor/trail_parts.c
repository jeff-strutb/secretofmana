/* trail_parts.c: the parts that trail behind a boss one after the other, each on the path of the one before it. */
#include "actor/trail_parts.h"

#include "actor/actor.h"
#include "actor/actor_math.h"
#include "actor/boss_scripts.h"
#include "actor/holder_enemy.h"
#include "sprite/script_run.h"

/* The states of a part; none leads to 2 to 5, which did the same as the burst. An owner in state 7 or later, be it the boss or a
   part, is past its burst. */
enum { TRAIL_START, TRAIL_FOLLOW, TRAIL_BURST = 6, TRAIL_END };

/*
 * @routine C2:7938 EnemyTrailMove
 * WHAT IT DOES: Movement each frame: the part goes where its owner was five moves ago, bobbing up and down. The row of places
 * moves up only when the owner has moved.
 */
static void EnemyTrailMove(Actor *a)
{
    enum { TURN = 0x10 };
    EnemyTrailOwn *own = trail_own(a);
    s16 across = whole(a->boss.owner->boss.place_x);
    s16 down = whole(a->boss.owner->boss.place_y);
    int newest = COUNT(own->path) - 1;
    s32 swing;

    set_whole(&a->boss.place_x, own->path[0].x);
    set_whole(&a->boss.place_y, own->path[0].y);
    own->angle += TURN;
    swing = ActorCosine(own->angle) * own->width;
    walk_on_mark_word((u32)swing);
    set_whole(&a->boss.altitude, (s16)((swing >> 8) + own->width));

    if (across == own->path[newest].x && down == own->path[newest].y)
        return;
    for (int i = 0; i < newest; i++)
        own->path[i] = own->path[i + 1];
    own->path[newest].x = across;
    own->path[newest].y = down;
}

/*
 * @routine C2:77D7 EnemyTrailStart
 * @routine C2:7802 EnemyTrailTurningStart
 * WHAT IT DOES: First state: brings the part into play where its owner is.
 */
static void start(Actor *a, int animation)
{
    set_whole(&a->boss.place_x, whole(a->boss.owner->boss.place_x));
    set_whole(&a->boss.place_y, whole(a->boss.owner->boss.place_y));
    ActorSetAnimation(a, animation);
    boss_show(a, true);
    a->boss.state++;
    a->boss.move_routine = EnemyTrailMove;
}

/*
 * @routine C2:79E3 EnemyTrailSignalFromPart
 * @routine C2:7A09 EnemyTrailSignalUnseen
 * WHAT IT DOES: The bulge that runs down the row goes one step along: into this part, through it, and out to where it is shown.
 */
static void pass_signal(EnemyTrailOwn *own, bool comes)
{
    own->signal[2] = own->signal[1];
    own->signal[1] = own->signal[0];
    own->signal[0] = comes;
}

/*
 * @routine C2:79B8 EnemyTrailSignalFromBoss
 * WHAT IT DOES: The first part of the row takes the bulge from the boss, the others from the part before them.
 */
static bool signal_of_owner(Actor *owner)
{
    enum { SIGNAL = 0xFFFF };
    bool comes;

    if (owner != &g.actors[HEROES])
        return trail_own(owner)->signal[1];
    comes = holder_own(owner)->signal == SIGNAL;
    holder_own(owner)->signal = 0;
    return comes;
}

static void show_signal(Actor *a)
{
    enum { ANIMATION_BULGE = 0x13B };

    if (trail_own(a)->signal[2])
        ActorSetAnimation(a, ANIMATION_BULGE);
}

/* The way its picture is turned over across. */
static void set_turned(Actor *a, u16 turned)
{
    a->boss.look = (u16)((a->boss.look & ~(LOOK_MIRROR_ACROSS | LOOK_MIRROR_DOWN)) | turned);
}

static int direction_of_owner(const Actor *a)
{
    const Actor *owner = a->boss.owner;

    return ActorDirectionOf4(whole(a->boss.place_x), whole(a->boss.place_y), whole(owner->boss.place_x),
                             whole(owner->boss.place_y));
}

/* An owner that has burst takes the part with it. */
static bool owner_is_gone(Actor *a)
{
    if (a->boss.owner->boss.state < TRAIL_END)
        return false;
    a->boss.state = TRAIL_BURST;
    return true;
}

/*
 * @routine C2:7831 EnemyTrailFollow
 * @routine C2:78AA EnemyTrailFaceOwner
 * WHAT IT DOES: Second state of the first kind: faces its owner and passes the bulge down the row.
 */
static void follow(Actor *a)
{
    if (owner_is_gone(a))
        return;
    set_turned(a, data.enemy_trail_turned[direction_of_owner(a)]);
    pass_signal(trail_own(a), signal_of_owner(a->boss.owner));
    show_signal(a);
}

/*
 * @routine C2:785D EnemyTrailTurningFollow
 * @routine C2:78DC EnemyTrailPictureToOwner
 * WHAT IT DOES: Second state of the second kind: shows the picture for its owner's direction and passes the bulge on, which only
 * the first form shows.
 */
static void follow_turning(Actor *a)
{
    const u16le *animations = a->boss.variant == 0 ? data.enemy_trail_animations : data.enemy_trail_animations_2;
    int direction;

    if (owner_is_gone(a))
        return;
    direction = direction_of_owner(a);
    ActorSetAnimation(a, animations[direction]);
    set_turned(a, data.enemy_trail_turned_2[direction]);
    pass_signal(trail_own(a), trail_own(a->boss.owner)->signal[1]);
    if (a->boss.variant == 0)
        show_signal(a);
}

/*
 * @routine C2:7886 EnemyTrailBurst
 * WHAT IT DOES: Third state of both kinds: the part bursts.
 */
static void burst(Actor *a)
{
    enum { ANIMATION_BURST = 0x15C };

    a->boss.state++;
    a->boss.look = LOOK_STORE_TILES | LOOK_FIRST_SLOTS | LOOK_ANIMATED | LOOK_SOLID | 1;
    ActorSetAnimation(a, ANIMATION_BURST);
    a->boss.frames = 0;
}

/*
 * @routine C2:789C EnemyTrailEnd
 * WHAT IT DOES: Last state of both kinds: the part goes when its burst is over.
 */
static bool end(Actor *a)
{
    if (a->boss.animation_runs != 0)
        return false;
    boss_show(a, false);
    return true;
}

/* What the two kinds have in common once they follow no more. */
static bool ends(Actor *a)
{
    if (a->boss.state >= TRAIL_END)
        return end(a);
    burst(a);
    return false;
}

/*
 * @routine C2:77A7 EnemyTrailUpdate
 * WHAT IT DOES: Runs the state of a trailing part of the first kind.
 */
bool EnemyTrailUpdate(Actor *a)
{
    enum { ANIMATION = 0x13C };

    if (a->boss.state > TRAIL_FOLLOW)
        return ends(a);
    if (a->boss.state == TRAIL_START)
        start(a, ANIMATION);
    else
        follow(a);
    return false;
}

/*
 * @routine C2:77BF EnemyTrailTurningUpdate
 * WHAT IT DOES: Runs the state of a trailing part of the second kind, which has pictures for up and down.
 */
bool EnemyTrailTurningUpdate(Actor *a)
{
    enum { ANIMATION = 0x140 };

    if (a->boss.state > TRAIL_FOLLOW)
        return ends(a);
    if (a->boss.state == TRAIL_START)
        start(a, ANIMATION + a->boss.variant);
    else
        follow_turning(a);
    return false;
}
