/* actor_companions.c: small actors made for others: a shadow, a picture carried along, one that plays once. */
#include "actor/actor_companions.h"

#include "actor/actor.h"
#include "actor/boss_scripts.h"
#include "menu/text.h"

enum { COMPANION_STARTS, COMPANION_GOES_ON };

/* Its place without the fractions, on the ground. */
static void stand_on_ground(Actor *a)
{
    a->boss.place_x = (s32)((u32)a->boss.place_x & 0xFFFF0000);
    a->boss.place_y = (s32)((u32)a->boss.place_y & 0xFFFF0000);
    set_whole(&a->boss.altitude, 0);
}

/*
 * @routine C2:3182 ActorShadowMove
 * WHAT IT DOES: Puts the shadow under its owner: at the owner's place, at its feet.
 */
static void ActorShadowMove(Actor *a)
{
    const Actor *owner = a->boss.owner;

    set_whole(&a->boss.place_x, whole(owner->boss.place_x));
    set_whole(&a->boss.place_y, (s16)(whole(owner->boss.place_y) + owner->boss.feet));
}

/*
 * @routine C2:311D ActorShadowUpdate
 * @routine C2:3129 ActorShadowStart
 * @routine C2:3151 ActorShadowWatch
 * WHAT IT DOES: The state routine of a shadow: it keeps the size its owner asks for, and ends when the owner wants none.
 */
bool ActorShadowUpdate(Actor *a)
{
    u16 size = a->boss.owner->boss.shadow_size;

    if (a->boss.state == COMPANION_STARTS) {
        a->boss.state = COMPANION_GOES_ON;
        stand_on_ground(a);
        a->boss.every_other_frame = 1;
        ActorSetAnimation(a, data.shadow_animations[a->boss.shadow_size]);
        a->boss.move_routine = ActorShadowMove;
    }
    if (size == 0)
        return true;
    if (size != a->boss.shadow_size) {
        a->boss.shadow_size = size;
        ActorSetAnimation(a, data.shadow_animations[size]);
    }
    return false;
}

/*
 * @routine C2:3385 ActorMakeShadow
 * WHAT IT DOES: Gives an actor a shadow of its own, in the same place on the same layer.
 */
void ActorMakeShadow(Actor *owner, int size)
{
    Actor *shadow;

    owner->boss.shadow_size = (u16)size;
    owner->boss.body_size = (u16)size;
    shadow = ActorMake(ActorShadowUpdate,
                       (owner->boss.look & (LOOK_SCROLLS | LOOK_ON_FIRST_LAYER)) | LOOK_ANIMATED | LOOK_HELPER);
    /* Without a free actor the original wrote the shadow's four words into variables of the layers' scrolling and of the
       events, which are worked out anew before anything reads them. */
    if (shadow == NULL)
        return;
    shadow->boss.owner = owner;
    shadow->boss.shadow_size = (u16)size;
    set_whole(&shadow->boss.place_x, whole(owner->boss.place_x));
    set_whole(&shadow->boss.place_y, whole(owner->boss.place_y));
}

/*
 * @routine C2:3197 ActorFlashUpdate
 * @routine C2:31A3 ActorFlashStart
 * @routine C2:31C9 ActorFlashWatch
 * WHAT IT DOES: The state routine of an actor that plays the animation of a blast once, before all others, and is gone.
 */
bool ActorFlashUpdate(Actor *a)
{
    if (a->boss.state == COMPANION_STARTS) {
        a->boss.state = COMPANION_GOES_ON;
        a->screen_y = 0x7FFF;
        a->plane = 1;
        a->new_frame = 0;
        stand_on_ground(a);
        boss_show(a, true);
        ActorSetAnimation(a, 0x15C);
    }
    return a->boss.animation_runs == 0;
}

/*
 * @routine C2:31D4 ActorCarriedUpdate
 * @routine C2:31E0 ActorCarriedStart
 * @routine C2:31F7 ActorCarriedFollow
 * WHAT IT DOES: The state routine of a picture that another actor carries along, until its animation is over.
 */
bool ActorCarriedUpdate(Actor *a)
{
    const Actor *carrier = a->boss.owner;

    if (a->boss.state == COMPANION_STARTS) {
        a->boss.state = COMPANION_GOES_ON;
        boss_show(a, true);
        a->screen_y = 0x7FF;
        ActorSetAnimation(a, a->boss.animation);
    }
    set_whole(&a->boss.place_x, (s16)(whole(carrier->boss.place_x) + carried_own(a)->x));
    set_whole(&a->boss.place_y, (s16)(whole(carrier->boss.place_y) + carried_own(a)->y));
    return a->boss.animation_runs == 0;
}

/*
 * @routine C2:3D34 ActorHelperFarUpdate
 * WHAT IT DOES: The state routine of the actor that holds the place of the text in a flight: set up in its first frame, it
 * then stays for good.
 */
bool ActorHelperFarUpdate(Actor *a)
{
    if (a->boss.state == COMPANION_STARTS) {
        a->boss.state = COMPANION_GOES_ON;
        FlightTextActorSetUp(a);
    }
    return false;
}
