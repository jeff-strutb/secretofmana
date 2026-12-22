/* Actor scripts: on which side of the actor is its target? */
#include "som.h"

/* The high byte of the direction routine's answer: the side the target is mainly on,
   and above it how far the target is off that line, in steps of 16 pixels. */
enum { RIGHT = 1, LEFT = 2, BELOW = 4, ABOVE = 8, OFF_LINE = 0xF0 };
enum { NOT_IN_COLUMN = OFF_LINE | LEFT | RIGHT, NOT_IN_ROW = OFF_LINE | ABOVE | BELOW };
/* What the distance routine answers: the ring of 16 pixels, up to so many pixels. */
enum { RING_48 = 4, RING_64 = 8, RING_FAR = 0x30 };

/* A condition that holds steps over the jump written after it; one that does not takes it. */
static u16 go_on_if(bool holds, u16 actor)
{
    return holds ? ActorScriptSkipJumpAt1(actor) : ActorScriptJumpAt1(actor);
}

static bool on_side(u16 target, u16 actor, u8 sides)
{
    return (HI(ActorDirectionTo(target, actor)) & sides) != 0;
}

/* The target is in the actor's row or column and no further than the ring. */
static bool in_line(u16 target, u16 actor, u8 wrong, u8 ring)
{
    if (on_side(target, actor, wrong)) {
        return false;
    }
    return ActorRangeTo(target, actor) <= ring;
}

/*
 * @routine C1:0F71 ActorScriptIfFirstInColumnWithin64
 * WHAT IT DOES: Script command $66. Goes on if the first target is straight above or below
 * the actor and within 64 pixels, else jumps.
 * HOW: The target may be up to 15 pixels off the line. An actor 256 or more pixels away
 * along one axis counts as in the 64 pixel ring too. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstInColumnWithin64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_COLUMN, RING_64), actor);
}

/*
 * @routine C1:0F90 ActorScriptIfFirstInColumnWithin48
 * WHAT IT DOES: Script command $68. Goes on if the first target is straight above or below
 * the actor and within 48 pixels, else jumps.
 * HOW: The target may be up to 15 pixels off the line. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstInColumnWithin48(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_COLUMN, RING_48), actor);
}

/*
 * @routine C1:0FAF ActorScriptIfFirstInColumnAnywhere
 * WHAT IT DOES: Script command $6A. Goes on if the first target is straight above or below
 * the actor and at any distance, else jumps.
 * HOW: The target may be up to 15 pixels off the line. No distance fails the last test.
 * Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstInColumnAnywhere(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_COLUMN, RING_FAR), actor);
}

/*
 * @routine C1:0FCE ActorScriptIfFirstInRowWithin64
 * WHAT IT DOES: Script command $6F. Goes on if the first target is straight beside the
 * actor and within 64 pixels, else jumps.
 * HOW: The target may be up to 15 pixels off the line. An actor 256 or more pixels away
 * along one axis counts as in the 64 pixel ring too. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstInRowWithin64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_ROW, RING_64), actor);
}

/*
 * @routine C1:0FED ActorScriptIfFirstInRowWithin48
 * WHAT IT DOES: Script command $71. Goes on if the first target is straight beside the
 * actor and within 48 pixels, else jumps.
 * HOW: The target may be up to 15 pixels off the line. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstInRowWithin48(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_ROW, RING_48), actor);
}

/*
 * @routine C1:100C ActorScriptIfFirstInRowAnywhere
 * WHAT IT DOES: Script command $73. Goes on if the first target is straight beside the
 * actor and at any distance, else jumps.
 * HOW: The target may be up to 15 pixels off the line. No distance fails the last test.
 * Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstInRowAnywhere(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_ROW, RING_FAR), actor);
}

/*
 * @routine C1:102B ActorScriptIfSecondInColumnWithin64
 * WHAT IT DOES: Script command $67. Goes on if the second target is straight above or below
 * the actor and within 64 pixels, else jumps.
 * HOW: The target may be up to 15 pixels off the line. An actor 256 or more pixels away
 * along one axis counts as in the 64 pixel ring too. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondInColumnWithin64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_COLUMN, RING_64), actor);
}

/*
 * @routine C1:104A ActorScriptIfSecondInColumnWithin48
 * WHAT IT DOES: Script command $69. Goes on if the second target is straight above or below
 * the actor and within 48 pixels, else jumps.
 * HOW: The target may be up to 15 pixels off the line. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondInColumnWithin48(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_COLUMN, RING_48), actor);
}

/*
 * @routine C1:1069 ActorScriptIfSecondInColumnAnywhere
 * WHAT IT DOES: Script command $6B. Goes on if the second target is straight above or below
 * the actor and at any distance, else jumps.
 * HOW: The target may be up to 15 pixels off the line. No distance fails the last test.
 * Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondInColumnAnywhere(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_COLUMN, RING_FAR), actor);
}

/*
 * @routine C1:1088 ActorScriptIfSecondInRowWithin64
 * WHAT IT DOES: Script command $70. Goes on if the second target is straight beside the
 * actor and within 64 pixels, else jumps.
 * HOW: The target may be up to 15 pixels off the line. An actor 256 or more pixels away
 * along one axis counts as in the 64 pixel ring too. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondInRowWithin64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_ROW, RING_64), actor);
}

/*
 * @routine C1:10A7 ActorScriptIfSecondInRowWithin48
 * WHAT IT DOES: Script command $72. Goes on if the second target is straight beside the
 * actor and within 48 pixels, else jumps.
 * HOW: The target may be up to 15 pixels off the line. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondInRowWithin48(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_ROW, RING_48), actor);
}

/*
 * @routine C1:10C6 ActorScriptIfSecondInRowAnywhere
 * WHAT IT DOES: Script command $74. Goes on if the second target is straight beside the
 * actor and at any distance, else jumps.
 * HOW: The target may be up to 15 pixels off the line. No distance fails the last test.
 * Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondInRowAnywhere(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && in_line(target.x, actor, NOT_IN_ROW, RING_FAR), actor);
}

/*
 * @routine C1:10E5 ActorScriptIfFirstAbove
 * WHAT IT DOES: Script command $75. Goes on if the first target is above the actor, else
 * jumps.
 * HOW: Looks at the main direction only: the axis on which the two are further apart.
 * Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstAbove(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && on_side(target.x, actor, ABOVE), actor);
}

/*
 * @routine C1:10FB ActorScriptIfFirstBelow
 * WHAT IT DOES: Script command $77. Goes on if the first target is below the actor, else
 * jumps.
 * HOW: Looks at the main direction only: the axis on which the two are further apart.
 * Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstBelow(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && on_side(target.x, actor, BELOW), actor);
}

/*
 * @routine C1:1111 ActorScriptIfFirstLeft
 * WHAT IT DOES: Script command $79. Goes on if the first target is to the left of the
 * actor, else jumps.
 * HOW: Looks at the main direction only: the axis on which the two are further apart.
 * Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstLeft(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && on_side(target.x, actor, LEFT), actor);
}

/*
 * @routine C1:1127 ActorScriptIfFirstRight
 * WHAT IT DOES: Script command $7B. Goes on if the first target is to the right of the
 * actor, else jumps.
 * HOW: Looks at the main direction only: the axis on which the two are further apart.
 * Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstRight(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);

    return go_on_if(target.z && on_side(target.x, actor, RIGHT), actor);
}

/*
 * @routine C1:113D ActorScriptIfSecondAbove
 * WHAT IT DOES: Script command $76. By its place among the commands it asks whether the
 * second target is above the actor; it goes on if that target is to the left or right, else
 * jumps.
 * HOW: All four commands about the second target test the same two bits, left and right,
 * where those about the first target have a bit each: an original bug, or a set never
 * finished. Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondAbove(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && on_side(target.x, actor, LEFT | RIGHT), actor);
}

/*
 * @routine C1:1153 ActorScriptIfSecondBelow
 * WHAT IT DOES: Script command $78. By its place among the commands it asks whether the
 * second target is below the actor; it goes on if that target is to the left or right, else
 * jumps.
 * HOW: All four commands about the second target test the same two bits, left and right,
 * where those about the first target have a bit each: an original bug, or a set never
 * finished. Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondBelow(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && on_side(target.x, actor, LEFT | RIGHT), actor);
}

/*
 * @routine C1:1169 ActorScriptIfSecondLeft
 * WHAT IT DOES: Script command $7A. By its place among the commands it asks whether the
 * second target is to the left of the actor; it goes on if that target is to the left or
 * right, else jumps.
 * HOW: All four commands about the second target test the same two bits, left and right,
 * where those about the first target have a bit each: an original bug, or a set never
 * finished. Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondLeft(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && on_side(target.x, actor, LEFT | RIGHT), actor);
}

/*
 * @routine C1:117F ActorScriptIfSecondRight
 * WHAT IT DOES: Script command $7C. By its place among the commands it asks whether the
 * second target is to the right of the actor; it goes on if that target is to the left or
 * right, else jumps.
 * HOW: All four commands about the second target test the same two bits, left and right,
 * where those about the first target have a bit each: an original bug, or a set never
 * finished. Without a target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondRight(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);

    return go_on_if(target.z && on_side(target.x, actor, LEFT | RIGHT), actor);
}
