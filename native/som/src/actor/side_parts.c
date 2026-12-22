/* side_parts.c: the two parts at the sides of a boss, which copy its place and pictures, and the letting go of a caught
   character. */
#include "actor/side_parts.h"

#include "actor/actor.h"
#include "data/tables.h"
#include "engine/objects.h"

enum {
    ANIMATION_FIRST = 0x87,
    OWNER_GONE = 6,                     /* from this state on the boss has no parts */
    BELOW = 40, HIGHER = 80,            /* nearer to the front than the boss, and seen 40 dots above him */
    ACT_FREE_AGAIN = 0x0E
};

/*
 * @routine C2:5329 EnemySideBossLetGo
 * WHAT IT DOES: Lets go of the character the boss had caught. He gets up, unless something is under way on him.
 * HOW: The original means to leave that out for a beaten boss too, but looks at the ailment that confuses.
 */
void EnemySideBossLetGo(Actor *a)
{
    Actor *hero = &g.actors[a->boss.nearest_hero];

    if (hero->effect == 0 && !(a->condition & AILMENT_CONFUSED))
        hero->act = ACT_FREE_AGAIN;
    hero->ailment_timers[TIMER_DOWN] = 1;
    hero->look_flags &= (u8)~OBJECT_HIDDEN;
}

/*
 * @routine C2:539F EnemySidePartMove
 * WHAT IT DOES: Movement each frame: the part stands where its boss does.
 */
static void moves(Actor *a)
{
    const Actor *boss = a->boss.owner;

    set_whole(&a->boss.place_y, (s16)(whole(boss->boss.place_y) + BELOW));
    set_whole(&a->boss.place_x, whole(boss->boss.place_x));
    set_whole(&a->boss.altitude, (s16)(whole(boss->boss.altitude) + HIGHER));
}

/*
 * @routine C2:5360 EnemySidePartStart
 * WHAT IT DOES: Puts a part in play with its first picture and its movement; the second part is turned over.
 */
static void starts(Actor *a)
{
    a->boss.state = 1;
    a->state = 1;
    a->effect_done = 0;
    side_part_own(a)->animation = ANIMATION_FIRST;
    ActorSetAnimation(a, ANIMATION_FIRST);
    a->boss.move_routine = moves;
    if (side_part_own(a)->second)
        a->boss.look |= LOOK_MIRROR_ACROSS;
}

/*
 * @routine C2:53BD EnemySidePartPicture
 * WHAT IT DOES: Gives a part the animation that goes with its boss's present picture.
 */
static void keep_picture(Actor *a)
{
    SidePartOwn *own = side_part_own(a);
    const u16le *animations = own->second ? data.side_part_animations_second : data.side_part_animations_first;
    u16 animation = animations[a->boss.owner->boss.step];

    if (animation != own->animation) {
        own->animation = animation;
        ActorSetAnimation(a, animation);
    }
}

/*
 * @routine C2:5354 EnemySidePartUpdate
 * @routine C2:538B EnemySidePartFollow
 * WHAT IT DOES: One frame of a side part: keeps its picture in step with its boss until that is beaten.
 */
bool EnemySidePartUpdate(Actor *a)
{
    if (a->boss.state == 0)
        starts(a);
    if (a->boss.owner->boss.state >= OWNER_GONE)
        return true;
    keep_picture(a);
    return false;
}
