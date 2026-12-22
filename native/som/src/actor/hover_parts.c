/* hover_parts.c: the two loose parts of the hovering boss: one at its body and one on the ground. */
#include "actor/hover_enemy.h"

#include "actor/actor.h"
#include "actor/actor_strikes.h"
#include "data/data.h"

enum { PART_STARTS, PART_FOLLOWS, PART_ENDS };  /* a part's boss.state */
enum { OWNER_GOING = 6 };                       /* from this state on the boss has begun to go */

/* Shows the animation of the row that goes with the boss's step, if it is another one. */
static void show_as_owner(Actor *part, const u16le *animations)
{
    u16 animation = animations[part->boss.owner->boss.step];

    if (animation == hover_part_own(part)->animation_shown)
        return;
    hover_part_own(part)->animation_shown = animation;
    ActorSetAnimation(part, animation);
}

static void come_into_play(Actor *part, int animation, ActorRoutine movement)
{
    part->state = 1;
    part->effect_done = 0;
    ActorSetAnimation(part, animation);
    part->boss.state = PART_FOLLOWS;
    part->boss.move_routine = movement;
    hover_part_own(part)->animation_shown = 0;
}

/*
 * @routine C2:8E1A HoverBodyMove
 * WHAT IT DOES: Movement in each frame: keeps the part 8 dots right of the boss and 56 below, at the boss's height.
 */
static void body_move(Actor *part)
{
    const Actor *owner = part->boss.owner;

    set_whole(&part->boss.place_x, (s16)(whole(owner->boss.place_x) + 8));
    set_whole(&part->boss.place_y, (s16)(whole(owner->boss.place_y) + 56));
    set_whole(&part->boss.altitude, whole(owner->boss.altitude));
}

/*
 * @routine C2:8DF0 HoverBodyFollow
 * WHAT IT DOES: The part strikes the characters for the boss and shows the animation that goes with the boss's; true when
 * the boss is going.
 */
static bool body_follow(Actor *part)
{
    ActorOwnerHitsHero(part);
    if (part->boss.owner->boss.state >= OWNER_GOING)
        return true;
    show_as_owner(part, data.hover_body_animations);
    return false;
}

/*
 * @routine C2:8DCA HoverBodyUpdate
 * @routine C2:8DD6 HoverBodyStart
 * WHAT IT DOES: One frame of the part that hangs on the boss's body; it starts and follows in the same frame.
 */
bool HoverBodyUpdate(Actor *part)
{
    if (part->boss.state == PART_STARTS)
        come_into_play(part, 0x157, body_move);
    return body_follow(part);
}

/*
 * @routine C2:8E92 HoverShadowMove
 * WHAT IT DOES: Movement in each frame: keeps the part under the boss, higher on the screen the higher the boss flies.
 */
static void shadow_move(Actor *part)
{
    const Actor *owner = part->boss.owner;
    u16 height = (u16)whole(owner->boss.altitude);

    set_whole(&part->boss.place_x, whole(owner->boss.place_x));
    set_whole(&part->boss.place_y, (s16)(whole(owner->boss.place_y) - height / 2));
}

/*
 * @routine C2:8E60 HoverShadowFollow
 * WHAT IT DOES: Shows the animation that goes with the boss's, until the boss is going: then a last one, and the end.
 */
static void shadow_follow(Actor *part)
{
    if (part->boss.owner->boss.state >= OWNER_GOING) {
        part->boss.state = PART_ENDS;
        ActorSetAnimation(part, 0x133);
        return;
    }
    show_as_owner(part, data.hover_shadow_animations);
}

/*
 * @routine C2:8E38 HoverShadowUpdate
 * @routine C2:8E46 HoverShadowStart
 * @routine C2:8E90 HoverShadowEnd
 * WHAT IT DOES: One frame of the part that stays under the boss; it starts and follows in the same frame, and is gone in
 * the frame after the boss has begun to go.
 */
bool HoverShadowUpdate(Actor *part)
{
    if (part->boss.state == PART_ENDS)
        return true;
    if (part->boss.state == PART_STARTS)
        come_into_play(part, 0x15A, shadow_move);
    shadow_follow(part);
    return false;
}
