/* object_obey.c: what an object does by the order its script has given. */
#include "audio/sound.h"
#include "engine/object_animate.h"
#include "engine/object_appear.h"
#include "engine/object_life.h"
#include "engine/objects.h"
#include "engine/party.h"
#include "engine/spells.h"
#include "engine/weapon_charge.h"
#include "plus/plus.h"

static void stand_still(Actor *a)
{
    a->speed_x = 0;
    a->speed_y = 0;
    a->rise = 0;
}

/* The animation of the order's number is started, and the script need not wait for it. */
static void take_pose(Actor *a)
{
    a->animation = a->order_values[0];
    a->deed = DEED_POSE;
    a->order_done = true;
    a->animated = ANIMATE_ANEW;
    stand_still(a);
}

/* An actor of another kind comes, in a spare record, beside the one that calls it. */
static void call_kind(const Actor *a)
{
    Actor *called = ObjectFindSpare(a);

    if (called == NULL) {
        return;
    }
    ObjectCopyRecord(called, a);
    called->place_kind = called->order_values[0];
    called->kind = called->order_values[0];
    called->leaves_for_good = true;
    called->state = ACTOR_IN_PLAY;
    called->asleep = false;
    ObjectSetPalettePlaces();
    ObjectCopyKindValues(called);
    ObjectLoadColoursAndLook(called);
}

static void turn_into(Actor *a, u8 kind)
{
    a->asleep = false;
    a->place_kind = kind;
    a->kind = kind;
    a->leaves_for_good = true;
    ObjectCopyKindValues(a);
    ObjectLoadColoursAndLook(a);
    a->animated = ANIMATE_ANEW;
    a->part_cycle.flags = 0;
    a->palette_cycle.flags = 0;
    a->body_pieces = 0;
    a->held_pieces = 0;
    a->deed = DEED_NONE;
    a->stun = 0;
    a->order_done = false;
    a->walk_length = 0;
}

/*
 * @routine C1:DB27 ObjectWalkFacing
 * WHAT IT DOES: The direction an object faces for the sides its order to walk names, and whether it goes at a slant. Right and left
 * come first; without a side it is up.
 */
static u8 ObjectWalkFacing(Actor *a, u8 sides)
{
    if (sides & SIDE_RIGHT) {
        if (sides & SIDE_DOWN) {
            a->slant = 1;
        } else if (sides & SIDE_UP) {
            a->slant = -1;
        }
        return FACING_RIGHT;
    }
    if (sides & SIDE_LEFT) {
        if (sides & SIDE_DOWN) {
            a->slant = -1;
        } else if (sides & SIDE_UP) {
            a->slant = 1;
        }
        return FACING_LEFT;
    }
    return sides & SIDE_DOWN ? FACING_DOWN : FACING_UP;
}

/* The animation starts anew only if it or the direction is another one. */
static void walk(Actor *a)
{
    u8 facing = a->facing;
    u8 animation = a->animation;

    a->walking = true;
    a->slant = 0;
    a->animation = a->order_values[1];
    a->walk_length = a->order_values[2];
    if (a->walk_length == 0) {
        a->order_done = true;           /* only a turn on the spot */
    }
    a->facing = ObjectWalkFacing(a, a->order_values[0]);
    if ((a->animated & 0xFF) == ANIMATE_ANEW || a->facing != facing || a->animation != animation) {
        a->animated = ANIMATE_ANEW;
        stand_still(a);
    }
}

/*
 * @routine C1:D942 ObjectObeyScript
 * WHAT IT DOES: Runs an object's script and does what the order that comes out of it says.
 *
 * What nobody_on_screen is afterwards matters only when the order is done and the animation goes on as it was: then nothing but an
 * attempt to charge changes it. An animation that starts makes it false in any case.
 */
bool ObjectObeyScript(Actor *a, ScriptCall call)
{
    a->order_done = false;
    ActorScriptRun(a, call);

    switch (a->order) {
    case ORDER_STAND:
        if (a->walking) {
            stand_still(a);
            a->slant = 0;
            a->animation = 0;
            a->walking = false;
            a->animated = ANIMATE_ANEW;
        }
        break;
    case ORDER_STRIKE:
        a->order_done = true;
        if (!plus(PLUS_TURBO_MODE))
            a->charges_alone = false;
        WeaponStrikeCharged(a, true);
        break;
    case ORDER_CHARGE_TOO:
    case ORDER_CHARGE:
        if (actor_is_hero(a) && g.map_has_fights && a->charge_step == 0 && a->charge_level == 0) {
            a->order_done = true;
            a->charges_alone = true;
            WeaponStrike(a);
            return false;
        }
        break;
    case ORDER_VANISH:
        if (!actor_is_hero(a)) {
            a->state = ACTOR_FREE;
            a->asleep = false;
        }
        break;
    case ORDER_END_CHARGE:
        PartyClearCharge(a);
        break;
    case ORDER_POSE:
        take_pose(a);
        break;
    case ORDER_CALL:
        call_kind(a);
        break;
    case ORDER_CAST:
        take_pose(a);
        MagicSpellGather(a);
        break;
    case ORDER_TURN_INTO:
        turn_into(a, a->order_values[1]);
        break;
    case ORDER_SOUND:
        /* the original goes astray behind it, with a return for the wrong kind of call; no script gives this order */
        sound_send_short(a->order_values[0], a->order_values[1], a->order_values[2]);
        break;
    case ORDER_WALK:
        walk(a);
        break;
    default:                            /* ORDER_NONE and ORDER_NOTHING */
        break;
    }
    return call.nobody_on_screen;
}
