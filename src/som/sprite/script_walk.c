/* Actor scripts: walking towards something, away from it, or just on. */
#include "som.h"

enum { WALK = 0xC1 };                   /* what the actor is to do */
enum { RIGHT = 1, LEFT = 2, BELOW = 4, ABOVE = 8 };
enum { WALK_LENGTH = 3, NO_TARGET = 0xFFFF };   /* the command's bytes; the script goes on */

/* Starts the walk: the direction, then the pose and the length from the script. Steps over the command. */
static u16 walk(u16 actor, u8 sides)
{
    wr8(actor_order_way + actor, sides);
    wr8(actor_order + actor, WALK);
    u16 at = rd16(actor_script_pos + actor);
    wr8(actor_order_pose + actor, rd8(actor_script_byte_1 + at));
    wr8(actor_order_length + actor, rd8(actor_script_byte_2 + at));
    wr16(actor_script_pos + actor, (u16)(at + WALK_LENGTH));
    return 0;
}

static void step_over(u16 actor)
{
    u16 at = rd16(actor_script_pos + actor);
    wr16(actor_script_pos + actor, (u16)(at + WALK_LENGTH));
}

u16 walk_test_place = 0x025B;

/*
 * @routine C1:19FE ActorScriptWalkToFirst
 * WHAT IT DOES: Script command $E4. Sends the actor towards its first target, in the pose
 * and for the length the script gives.
 * HOW: Takes the direction from the actor to the target, one of eight. Without a target on
 * the screen the command is stepped over.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
 * actor has something to do and the script rests, $FFFF if it goes on.
 */
u16 ActorScriptWalkToFirst(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    u16 result = NO_TARGET;

    if (target.z) {
        u16 way = ActorDirectionTo(target.x, actor);
        result = walk(actor, LO(way) & 0x0F);
    } else {
        step_over(actor);
    }
    return result;
}

/*
 * @routine C1:1A40 ActorScriptWalkToSecond
 * WHAT IT DOES: Script command $E5. Sends the actor towards its second target, in the pose
 * and for the length the script gives.
 * HOW: Takes the direction from the actor to the target, one of eight. Without a target on
 * the screen the command is stepped over.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
 * actor has something to do and the script rests, $FFFF if it goes on.
 */
u16 ActorScriptWalkToSecond(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    u16 result = NO_TARGET;

    if (target.z) {
        u16 way = ActorDirectionTo(target.x, actor);
        result = walk(actor, LO(way) & 0x0F);
    } else {
        step_over(actor);
    }
    return result;
}

/*
 * @routine C1:1A82 ActorScriptWalkFromFirst
 * WHAT IT DOES: Script command $E6. Sends the actor away from its first target, in the pose
 * and for the length the script gives.
 * HOW: Takes the direction from the target to the actor, one of eight. Without a target on
 * the screen the command is stepped over.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
 * actor has something to do and the script rests, $FFFF if it goes on; the actor's record.
 */
struct r_a16_y16 ActorScriptWalkFromFirst(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    u16 result = NO_TARGET;

    if (target.z) {
        u16 way = ActorDirectionTo(actor, target.x);
        result = walk(actor, LO(way) & 0x0F);
    } else {
        step_over(actor);
    }
    return (struct r_a16_y16){ result, actor };
}

/*
 * @routine C1:1AC8 ActorScriptWalkFromSecond
 * WHAT IT DOES: Script command $E7. Sends the actor away from its second target, in the
 * pose and for the length the script gives.
 * HOW: Takes the direction from the target to the actor, one of eight. Without a target on
 * the screen the command is stepped over.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
 * actor has something to do and the script rests, $FFFF if it goes on; the actor's record.
 */
struct r_a16_y16 ActorScriptWalkFromSecond(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    u16 result = NO_TARGET;

    if (target.z) {
        u16 way = ActorDirectionTo(actor, target.x);
        result = walk(actor, LO(way) & 0x0F);
    } else {
        step_over(actor);
    }
    return (struct r_a16_y16){ result, actor };
}

/*
 * @routine C1:1B0E ActorScriptWalkToFirstStraight
 * WHAT IT DOES: Script command $BE. Sends the actor towards its first target, straight, in
 * the pose and for the length the script gives.
 * HOW: Takes the direction from the actor to the target, on the axis on which the two are
 * further apart. Without a target on the screen the command is stepped over.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
 * actor has something to do and the script rests, $FFFF if it goes on.
 */
u16 ActorScriptWalkToFirstStraight(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    u16 result = NO_TARGET;

    if (target.z) {
        u16 way = ActorDirectionTo(target.x, actor);
        result = walk(actor, HI(way) & 0x0F);
    } else {
        step_over(actor);
    }
    return result;
}

/*
 * @routine C1:1B51 ActorScriptWalkFromFirstStraight
 * WHAT IT DOES: Script command $BF. Sends the actor away from its first target, straight,
 * in the pose and for the length the script gives.
 * HOW: Takes the direction from the target to the actor, on the axis on which the two are
 * further apart. Without a target on the screen the command is stepped over.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
 * actor has something to do and the script rests, $FFFF if it goes on; the actor's record.
 */
struct r_a16_y16 ActorScriptWalkFromFirstStraight(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    u16 result = NO_TARGET;

    if (target.z) {
        u16 way = ActorDirectionTo(actor, target.x);
        result = walk(actor, HI(way) & 0x0F);
    } else {
        step_over(actor);
    }
    return (struct r_a16_y16){ result, actor };
}

/*
 * @routine C1:1B98 ActorScriptWalkToFirstSlanting
 * WHAT IT DOES: Script command $FD. Sends the actor towards its first target, on a slant,
 * in the pose and for the length the script gives.
 * HOW: Takes the direction from the actor to the target, on both axes, always. Without a
 * target on the screen the command is stepped over.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
 * actor has something to do and the script rests, $FFFF if it goes on.
 */
u16 ActorScriptWalkToFirstSlanting(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    u16 result = NO_TARGET;

    if (target.z) {
        u16 way = ActorDirectionTo(target.x, actor);
        result = walk(actor, LO(way) >> 4);
    } else {
        step_over(actor);
    }
    return result;
}

/*
 * @routine C1:1BDC ActorScriptWalkFromFirstSlanting
 * WHAT IT DOES: Script command $FE. Sends the actor away from its first target, on a slant,
 * in the pose and for the length the script gives.
 * HOW: Takes the direction from the target to the actor, on both axes, always. Without a
 * target on the screen the command is stepped over.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: 0 if the
 * actor has something to do and the script rests, $FFFF if it goes on; the actor's record.
 */
struct r_a16_y16 ActorScriptWalkFromFirstSlanting(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    u16 result = NO_TARGET;

    if (target.z) {
        u16 way = ActorDirectionTo(actor, target.x);
        result = walk(actor, LO(way) >> 4);
    } else {
        step_over(actor);
    }
    return (struct r_a16_y16){ result, actor };
}

/*
 * @routine C1:1C24 ActorScriptWalkOn
 * WHAT IT DOES: Script command $E3. Sends the actor on the way it is moving, or facing if
 * it stands still, in the pose and for the length the script gives.
 * HOW: A speed along an axis, at $06 and $07 of the record, gives a direction on that axis.
 * The sign was to tell left from right and up from down, but the original has BIT $80 where
 * BIT #$80 is meant: it tests the speed against a byte 128 past its stack frame. That is
 * beyond the top of the stack, in the actors' work RAM, at $0255 to $025B by how many calls
 * are open: the high byte of one of the last products, or of half a guard's height. Where the
 * two have a bit in common the way is left or up, else right or down.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
 */
u16 ActorScriptWalkOn(u16 actor)
{
    u8 sides = 0;

    u8 speed_across = rd8(record_head + 6 + actor);
    if (speed_across != 0) {
        sides = (speed_across & rd8(walk_test_place)) ? LEFT : RIGHT;
    }
    u8 speed_down = rd8(record_head + 7 + actor);
    if (speed_down != 0) {
        sides |= (speed_down & rd8(walk_test_place)) ? ABOVE : BELOW;
    }
    if (sides == 0) {
        sides = ActorFacingDirection(actor);
    }
    return walk(actor, sides);
}

/*
 * @routine C1:1C8E ActorScriptWalk
 * WHAT IT DOES: Script command $E0. Sends the actor in the direction, in the pose and for
 * the length the script gives.
 * HOW: They are the three bytes after the command.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
 */
u16 ActorScriptWalk(u16 actor)
{
    wr8(actor_order + actor, WALK);
    u16 at = rd16(actor_script_pos + actor);
    wr8(actor_order_way + actor, rd8(actor_script_byte_1 + at));
    wr8(actor_order_pose + actor, rd8(actor_script_byte_2 + at));
    wr8(actor_order_length + actor, rd8(actor_script_byte_3 + at));
    return ActorScriptAdvanceStop(4, actor);
}
