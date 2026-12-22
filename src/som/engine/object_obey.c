/* What an object does by the order its script has given. */
#include "som.h"

enum {
    FIRST_ENEMY = 0x600,
    ORDER_DONE = 0x80,          /* $064: the script may go on */
    ANIMATION_ANEW = 0xFF,      /* $030: whatever comes next is started */
    ACTION_POSE = 0x40
};

static void stand_still(u16 x)
{
    wr8(object_speed_x + x, 0);
    wr8(object_speed_y + x, 0);
    wr8(object_rise + x, 0);
}

/* The animation of the order's number is started, and the script need not wait for it. */
static void take_pose(u16 x)
{
    wr8(object_animation + x, rd8(object_order_values + x));
    wr8(object_deed + x, ACTION_POSE);
    wr8(object_order_done + x, ORDER_DONE);
    wr8(object_animated + x, ANIMATION_ANEW);
    stand_still(x);
}

/*
 * @routine C1:D942 ObjectObeyScript
 * WHAT IT DOES: Runs an object's script and does what the order that comes out of it says.
 * HOW: The order is in $140 of the record, its bytes from $141 on. 1: stands still, if it was walking.
 * 2: strikes. 3, 4 and 6: 4 ends the object, the other two let an enemy get ready to strike while bit 7
 * of $ED is set and nothing is loaded. 5: calls another one like itself into a free record. 7: ends the
 * recharging of the weapon. $40: a pose. $43: calls an actor of the kind in $141. $44: a pose and
 * then the magic. $81: the object turns into the kind in $142. $C0: a sound. $C1: walks; $141 has
 * the sides, $142 the animation, $143 the length, 0 for a turn on the spot. The animation is only started
 * anew if it or the direction is another one. The word written to $030 then has $FF below and 0 above;
 * if $FF was there already it has 1 above, the upper byte of a stack address that running the script left
 * in the upper half of A. The stack of the game proper lies at $0100 to $01FF. It makes no difference: no
 * direction is $FF.
 * An original bug: after the sound of $C0 there is a near return though the routine is called from
 * another bank, which would go astray; the C returns as was meant.
 * WAITS: no.
 * Entry: x the record, v handed through. Exit: x the record, y and v as the last call leaves them.
 */
struct r_x16_y16_v ObjectObeyScript(u16 x, bool v)
{
    enum {
        STAND = 0x01, STRIKE = 0x02, VANISH = 0x04, CALL_OWN = 0x05, END_RECHARGE = 0x07,
        POSE = 0x40, CALL_KIND = 0x43, POSE_AND_CAST = 0x44, TURN_INTO = 0x81, SOUND = 0xC0, WALK = 0xC1
    };
    enum { STACK_PAGE = 0x01 };

    wr8(object_order_done + x, 0);
    u16 y = ActorDoorScriptRun(x, v);
    u8 order = rd8(object_order + x);
    struct r_x16_y16_v result = { x, y, v };

    switch (order) {
    case STAND:
        if (rd8(object_walking + x) != 0) {
            stand_still(x);
            wr8(object_slant + x, 0);
            wr8(object_animation + x, 0);
            wr8(object_walking + x, 0);
            wr8(object_animated + x, ANIMATION_ANEW);
        }
        return result;

    case STRIKE:
        wr8(object_order_done + x, ORDER_DONE);
        wr8(object_charges_alone + x, 0);
        return WeaponStrikeChargedFar(x, y, v);

    case 0x03:
    case 0x06: {
        if (x >= FIRST_ENEMY) {
            return result;
        }
        u8 playing = rd8(map_has_fights);
        result.v = (playing & 0x40) != 0;
        if (!(playing & 0x80)) {
            return result;
        }
        u8 recharging = rd8(hero_charge_step + x);
        recharging |= rd8(hero_charge_level + x);
        if (recharging != 0) {
            return result;
        }
        wr8(object_order_done + x, ORDER_DONE);
        wr8(object_charges_alone + x, 0x80);
        return WeaponStrikeFar(x, y, result.v);
    }

    case VANISH:
        wr8(object_state + x, 0);
        wr8(object_asleep + x, 0);
        return result;

    case CALL_OWN: {
        struct r_y16_c_v room = ObjectFindSpare(order, x, y);
        if (!room.c) {
            return (struct r_x16_y16_v){ x, room.y, room.v };
        }
        u16 called = ObjectCopyRecord(x, room.y);
        ObjectSetPalettePlacesFar();
        (void)ObjectLoadColours(called, room.v);
        wr8(object_leaves_for_good + called, 1);
        struct r_y16_v begun = ObjectLoadKindFar(called);
        return (struct r_x16_y16_v){ x, begun.y, begun.v };
    }

    case END_RECHARGE:
        (void)PartyClearCharge(order, x);
        return result;

    case POSE:
        take_pose(x);
        return result;

    case CALL_KIND: {
        struct r_y16_c_v room = ObjectFindSpare(order, x, y);
        if (!room.c) {
            return (struct r_x16_y16_v){ x, room.y, room.v };
        }
        u16 called = ObjectCopyRecord(x, room.y);
        u8 kind = rd8(object_order_values + called);
        wr8(object_place_kind + called, kind);
        wr8(object_body_kind + called, kind);
        wr8(object_leaves_for_good + called, 1);
        wr8(object_state + called, 1);
        wr8(object_asleep + called, 0);
        ObjectSetPalettePlacesFar();
        ObjectCopyKindValues(called);
        struct r_x16_y16_v begun = ObjectLoadColoursAndLookFar(called);
        return (struct r_x16_y16_v){ x, begun.y, begun.v };
    }

    case POSE_AND_CAST: {
        take_pose(x);
        struct r_a16_x16_y16_v cast = MagicSpellGather(0, x, y);
        return (struct r_x16_y16_v){ cast.x, cast.y, cast.v };
    }

    case TURN_INTO: {
        wr8(object_asleep + x, 0);
        u8 kind = rd8(object_order_values + 1 + x);
        wr8(object_place_kind + x, kind);
        wr8(object_body_kind + x, kind);
        wr8(object_leaves_for_good + x, 1);
        ObjectCopyKindValues(x);
        result = ObjectLoadColoursAndLookFar(x);
        x = result.x;
        wr8(object_animated + x, ANIMATION_ANEW);
        wr8(part_cycle_flags + x, 0);
        wr8(palette_cycle_flags + x, 0);
        wr8(object_body_pieces + x, 0);
        wr8(object_held_pieces + x, 0);
        wr8(object_deed + x, 0);
        wr8(object_stun + x, 0);
        wr8(object_order_done + x, 0);
        wr8(object_walk_length + x, 0);
        return result;
    }

    case SOUND:
        wr8(sound_order, rd8(object_order_values + x));
        wr8(sound_order + 1, rd8(object_order_values + 1 + x));
        wr8(sound_order + 2, rd8(object_order_values + 2 + x));
        SoundOrderDoor();
        return result;

    case WALK: {
        wr8(object_walking + x, 0x80);
        wr8(object_slant + x, 0);
        wr8(scratch_m, rd8(object_facing + x));
        wr8(scratch_n, rd8(object_animation + x));
        wr8(object_animation + x, rd8(object_order_values + 1 + x));
        u8 length = rd8(object_order_values + 2 + x);
        if (length == 0) {
            wr8(object_order_done + x, ORDER_DONE);
        }
        wr8(object_walk_length + x, length);
        wr8(object_facing + x, ObjectWalkFacing(x));
        u16 anew = W(STACK_PAGE, ANIMATION_ANEW);
        if (rd8(object_animated + x) != ANIMATION_ANEW) {
            u16 now = rd16(object_facing + x);
            if (now == rd16(scratch_m)) {
                return result;
            }
            anew = W(0, ANIMATION_ANEW);
        }
        wr16(object_animated + x, anew);
        wr16(object_speed_x + x, 0);
        wr16(object_rise + x, 0);
        return result;
    }

    default:
        return result;
    }
}

/*
 * @routine C1:DB27 ObjectWalkFacing
 * WHAT IT DOES: The direction an object faces for the sides its order to walk names.
 * HOW: Right and left come first. If one of them goes together with up or down, $013 of the record gets
 * what tells the slant: 1 for down to the right and up to the left, $80 for the other two. Without a side
 * it is up.
 * WAITS: no.
 * Entry: x the record, $141 of it the sides: 1 right, 2 left, 4 down, 8 up. Exit: a the direction: 0 up,
 * 1 down, 2 right, $82 left.
 */
u8 ObjectWalkFacing(u16 x)
{
    enum { RIGHT = 1, LEFT = 2, DOWN = 4, UP = 8 };

    u8 sides = rd8(object_order_values + x);
    if (sides & RIGHT) {
        if (sides & DOWN) {
            wr8(object_slant + x, 0x01);
        } else if (sides & UP) {
            wr8(object_slant + x, 0x80);
        }
        return 0x02;
    }
    if (sides & LEFT) {
        if (sides & DOWN) {
            wr8(object_slant + x, 0x80);
        } else if (sides & UP) {
            wr8(object_slant + x, 0x01);
        }
        return 0x82;
    }
    return sides & DOWN ? 0x01 : 0x00;
}
