/* Small actors made for others: a shadow, a picture carried along, one that plays once. */
#include "som.h"

/* The animation of a shadow of the given size. */
static u16 shadow_animation(u16 size)
{
    return rd16(shadow_animations + (u16)(size << 1));
}

/*
 * @routine C2:311D ActorShadowUpdate
 * WHAT IT DOES: The state routine of a shadow.
 * HOW: The state in $94 picks one of two routines.
 * WAITS: no.
 * Entry: self, the shadow's record. Exit: true when the shadow is over.
 */
bool ActorShadowUpdate(u16 self)
{
    return ActorShadowStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:3129 ActorShadowStart
 * WHAT IT DOES: First frame of a shadow.
 * HOW: Goes on to the next state, clears the height and the fractions of its place, takes the animation for
 * its size from a table and sets the routine that keeps it under its owner. Then it does its first check.
 * WAITS: no.
 * Entry: nothing. Exit: true when the shadow is over.
 */
bool ActorShadowStart(void)
{
    u16 self = rd16(actor_now);
    u16 animation;

    (void)inc16(actor_state + self);
    wr16(actor_x_part + self, 0);
    wr16(actor_y_part + self, 0);
    wr16(actor_altitude + self, 0);
    wr16(actor_every_other_frame + self, 1);
    animation = shadow_animation(rd16(actor_shadow_size + self));
    self = rd16(actor_now);
    ActorSetAnimation(animation, self);
    wr16(actor_move_routine + self, at_ActorShadowMove);
    return ActorShadowWatch();
}

/*
 * @routine C2:3151 ActorShadowWatch
 * WHAT IT DOES: Keeps the shadow at the size its owner asks for, and ends it when the owner wants none.
 * HOW: The owner's $A7 is the size, 0 for no shadow. A new size brings a new animation.
 * WAITS: no.
 * Entry: nothing. Exit: true when the shadow is over.
 */
bool ActorShadowWatch(void)
{
    u16 self = rd16(actor_now);
    u16 owner = rd16(actor_owner + self);
    u16 size = rd16(actor_shadow_size + owner);

    if (size == 0) {
        return true;
    }
    if (size != rd16(actor_shadow_size + self)) {
        u16 animation;

        wr16(actor_shadow_size + self, size);
        animation = shadow_animation(size);
        ActorSetAnimation(animation, rd16(actor_now));
    }
    return false;
}

/*
 * @routine C2:3182 ActorShadowMove
 * WHAT IT DOES: Puts the shadow under its owner.
 * HOW: The owner's place, with the owner's $A5 added downwards.
 * WAITS: no.
 * Entry: self, the shadow's record. Exit: nothing.
 */
void ActorShadowMove(u16 self)
{
    u16 owner = rd16(actor_owner + self);
    u16 down;

    wr16(actor_map_x + self, rd16(actor_map_x + owner));
    down = rd16(actor_map_y + owner);
    down = (u16)(down + rd16(actor_feet + owner));
    wr16(actor_map_y + self, down);
}

/*
 * @routine C2:3385 ActorMakeShadow
 * WHAT IT DOES: Gives an actor a shadow of its own.
 * HOW: Notes the size in the owner's record, then makes a new actor in the same place on the same layer that
 * keeps the owner's record in $B0. That there may be no free actor is not looked at: the maker then hands
 * back 9 in place of a record and the words go to low memory.
 * WAITS: no.
 * Entry: size, the shadow's size; owner, the record. Exit: nothing.
 */
void ActorMakeShadow(u16 size, u16 owner)
{
    u16 flags;
    u16 shadow;

    wr16(actor_shadow_size + owner, size);
    wr16(actor_body_size + owner, size);
    wr16(actor_scratch_1, size);
    wr16(actor_scratch_2, rd16(actor_map_x + owner));
    wr16(actor_scratch_3, rd16(actor_map_y + owner));
    flags = (u16)((rd16(actor_look + owner) & 0x0007) | 0x2800);
    shadow = ActorMake(at_ActorShadowUpdate, flags).x;
    wr16(actor_owner + shadow, rd16(actor_now));
    wr16(actor_shadow_size + shadow, rd16(actor_scratch_1));
    wr16(actor_map_x + shadow, rd16(actor_scratch_2));
    wr16(actor_map_y + shadow, rd16(actor_scratch_3));
}

/*
 * @routine C2:3197 ActorFlashUpdate
 * WHAT IT DOES: The state routine of an actor that plays animation $15C once and is gone.
 * HOW: The state in $94 picks one of two routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when it is over.
 */
bool ActorFlashUpdate(u16 self)
{
    return ActorFlashStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:31A3 ActorFlashStart
 * WHAT IT DOES: First frame of the actor that plays animation $15C once.
 * HOW: Puts it on the ground and, with $7FFF in $22, at the end of the drawing order; then the first check.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool ActorFlashStart(void)
{
    u16 self = rd16(actor_now);

    (void)inc16(actor_state + self);
    wr16(actor_screen_y + self, 0x7FFF);
    wr16(actor_plane + self, 1);
    wr16(actor_x_part + self, 0);
    wr16(actor_y_part + self, 0);
    wr16(actor_altitude + self, 0);
    wr16(actor_in_use + self, 1);
    ActorSetAnimation(0x015C, self);
    return ActorFlashWatch();
}

/*
 * @routine C2:31C9 ActorFlashWatch
 * WHAT IT DOES: Ends the actor once its animation has run out.
 * HOW: Looks at $9E, which is 0 then.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool ActorFlashWatch(void)
{
    u16 self = rd16(actor_now);

    return rd16(actor_animation_runs + self) == 0;
}

/*
 * @routine C2:31D4 ActorCarriedUpdate
 * WHAT IT DOES: The state routine of a picture that is carried along by another actor.
 * HOW: The state in $94 picks one of two routines.
 * WAITS: no.
 * Entry: self, the picture's record. Exit: true when it is over.
 */
bool ActorCarriedUpdate(u16 self)
{
    return ActorCarriedStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:31E0 ActorCarriedStart
 * WHAT IT DOES: First frame of a carried picture.
 * HOW: Shows it, with $7FF as its line in the drawing order, and starts the animation its maker had noted in
 * $9A. Then it is put in place.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool ActorCarriedStart(void)
{
    u16 self = rd16(actor_now);

    (void)inc16(actor_state + self);
    wr16(actor_in_use + self, 1);
    wr16(actor_screen_y + self, 0x07FF);
    ActorSetAnimation(rd16(actor_animation + self), self);
    return ActorCarriedFollow();
}

/*
 * @routine C2:31F7 ActorCarriedFollow
 * WHAT IT DOES: Puts the picture at its distance from the actor that carries it, until the animation is over.
 * HOW: The carrier's record is in $B0, the distance across and down in $B2 and $B4.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool ActorCarriedFollow(void)
{
    u16 self = rd16(actor_now);
    u16 carrier = rd16(actor_owner + self);
    u16 place;

    wr16(actor_scratch_1, rd16(actor_map_x + carrier));
    wr16(actor_scratch_2, rd16(actor_map_y + carrier));
    self = rd16(actor_now);
    place = rd16(actor_scratch_1);
    place = (u16)(place + rd16(actor_script_place + self));
    wr16(actor_map_x + self, place);
    place = rd16(actor_scratch_2);
    place = (u16)(place + rd16(actor_start_routine + self));
    wr16(actor_map_y + self, place);
    return rd16(actor_animation_runs + self) == 0;
}

/*
 * @routine C2:3D34 ActorHelperFarUpdate
 * WHAT IT DOES: The state routine of an actor that only calls bank C0: one routine in its first frame,
 * another in every later one.
 * HOW: The one for the later frames is a plain return in both versions, so nothing more happens. The actor
 * never ends by itself.
 * WAITS: as the first routine does.
 * Entry: self, the actor's record. Exit: false, it goes on.
 */
bool ActorHelperFarUpdate(u16 self)
{
    if (rd16(actor_state + self) == 0) {
        (void)inc16(actor_state + self);
        FlightDoorTextActor();
    } else {
        FlightDoorTextActorFrame();
    }
    return false;
}
