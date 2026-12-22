/* The two loose parts of the hovering boss: one below its body and one on the ground. */
#include "som.h"

/* From this state number on the boss has begun to go. */
enum { OWNER_GOING = 6 };

/*
 * @routine C2:8DCA HoverBodyUpdate
 * WHAT IT DOES: Runs the state of the part that hangs on the boss's body.
 * HOW: The state number ($94) picks the routine: start or follow.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the part may go.
 */
bool HoverBodyUpdate(u16 self)
{
    return HoverBodyStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:8DD6 HoverBodyStart
 * WHAT IT DOES: State 0: brings the part into play.
 * HOW: Animation $157, the movement that keeps it on the boss, no animation remembered yet; then the next
 * state at once.
 * WAITS: no.
 * Entry: nothing. Exit: true when the part may go.
 */
bool HoverBodyStart(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_in_use + self, 1);
    ActorSetAnimation(0x0157, self);
    inc16(actor_state + self);
    wr16(actor_move_routine + self, at_HoverBodyMove);
    wr16(actor_script_place + self, 0);
    return HoverBodyFollow();
}

/*
 * @routine C2:8DF0 HoverBodyFollow
 * WHAT IT DOES: State 1: touches the characters, shows the animation that goes with the boss's, and ends with
 * the boss.
 * HOW: The boss's frame number ($7A) picks an animation from a table; it is started only when it differs
 * from the last one, kept in $B2. A boss in state 6 or later takes the part away.
 * WAITS: no.
 * Entry: nothing. Exit: true when the boss is going.
 */
bool HoverBodyFollow(void)
{
    u16 self, owner, animation;

    (void)ActorOwnerHitsHero();
    self = rd16(actor_now);
    owner = rd16(actor_owner + self);
    if (rd16(actor_state + owner) >= OWNER_GOING) {
        return true;
    }
    animation = rd16(hover_body_animations + (u16)(rd16(actor_step + owner) << 1));
    self = rd16(actor_now);
    if (animation != rd16(actor_script_place + self)) {
        wr16(actor_script_place + self, animation);
        ActorSetAnimation(animation, self);
    }
    return false;
}

/*
 * @routine C2:8E1A HoverBodyMove
 * WHAT IT DOES: Movement each frame: keeps the part 8 right of the boss and 56 below, at the boss's height.
 * HOW: Copies the place and the height from the record in $B0.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void HoverBodyMove(u16 self)
{
    u16 owner = rd16(actor_owner + self);

    wr16(actor_map_x + self, (u16)(rd16(actor_map_x + owner) + 0x0008));
    wr16(actor_map_y + self, (u16)(rd16(actor_map_y + owner) + 0x0038));
    wr16(actor_altitude + self, rd16(actor_altitude + owner));
}

/*
 * @routine C2:8E38 HoverShadowUpdate
 * WHAT IT DOES: Runs the state of the part that stays under the boss.
 * HOW: The state number ($94) picks the routine: start, follow or end.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the part may go.
 */
bool HoverShadowUpdate(u16 self)
{
    return HoverShadowStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:8E46 HoverShadowStart
 * WHAT IT DOES: State 0: brings the part into play.
 * HOW: Animation $15A, the movement that keeps it under the boss, no animation remembered yet; then the
 * next state at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool HoverShadowStart(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_in_use + self, 1);
    ActorSetAnimation(0x015A, self);
    inc16(actor_state + self);
    wr16(actor_move_routine + self, at_HoverShadowMove);
    wr16(actor_script_place + self, 0);
    return HoverShadowFollow();
}

/*
 * @routine C2:8E60 HoverShadowFollow
 * WHAT IT DOES: State 1: shows the animation that goes with the boss's, until the boss is going.
 * HOW: The boss's frame number ($7A) picks an animation from a table, started only when it changes. With the
 * boss in state 6 or later animation $133 starts and the last state follows.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool HoverShadowFollow(void)
{
    u16 self = rd16(actor_now);
    u16 owner = rd16(actor_owner + self);
    u16 animation;

    if (rd16(actor_state + owner) >= OWNER_GOING) {
        inc16(actor_state + self);
        ActorSetAnimation(0x0133, self);
        return false;
    }
    animation = rd16(hover_shadow_animations + (u16)(rd16(actor_step + owner) << 1));
    self = rd16(actor_now);
    if (animation != rd16(actor_script_place + self)) {
        wr16(actor_script_place + self, animation);
        ActorSetAnimation(animation, self);
    }
    return false;
}

/*
 * @routine C2:8E90 HoverShadowEnd
 * WHAT IT DOES: State 2: the part is finished.
 * HOW: Hands back carry set, which takes the actor away.
 * WAITS: no.
 * Entry: nothing. Exit: true, the actor is done.
 */
bool HoverShadowEnd(void)
{
    return true;
}

/*
 * @routine C2:8E92 HoverShadowMove
 * WHAT IT DOES: Movement each frame: keeps the part under the boss, higher on the screen the higher the boss
 * flies.
 * HOW: Copies the boss's place, then takes half the boss's height from the place up and down.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void HoverShadowMove(u16 self)
{
    u16 owner = rd16(actor_owner + self);
    u16 lift;

    wr16(actor_map_x + self, rd16(actor_map_x + owner));
    wr16(actor_map_y + self, rd16(actor_map_y + owner));
    lift = rd16(actor_altitude + owner) >> 1;
    lift = (u16)((lift ^ rd16(word_ones)) + 1);
    wr16(actor_map_y + self, (u16)(lift + rd16(actor_map_y + self)));
}
