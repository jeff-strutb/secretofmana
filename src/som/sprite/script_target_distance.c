/* Actor scripts: how far away is the actor's target? */
#include "som.h"

/* What the distance routine answers: the ring of 16 pixels, up to so many pixels. */
enum { RING_16 = 1, RING_32 = 2, RING_48 = 4, RING_64 = 8, RING_96 = 0x10, RING_FAR = 0x30 };

/* A condition that holds steps over the jump written after it; one that does not takes it. */
static u16 go_on_if(bool holds, u16 actor)
{
    return holds ? ActorScriptSkipJumpAt1(actor) : ActorScriptJumpAt1(actor);
}

/*
 * @routine C1:1195 ActorScriptIfFirstAt16
 * WHAT IT DOES: Script command $34. Goes on if the first target is on the screen and up to
 * 16 pixels away, else jumps.
 * HOW: The target must be in that very ring; one that is nearer does not count. Without a
 * target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstAt16(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring == RING_16;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:11AA ActorScriptIfFirstAt32
 * WHAT IT DOES: Script command $3A. Goes on if the first target is on the screen and 17 to
 * 32 pixels away, else jumps.
 * HOW: The target must be in that very ring; one that is nearer does not count. Without a
 * target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstAt32(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring == RING_32;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:11BF ActorScriptIfFirstAt48
 * WHAT IT DOES: Script command $40. Goes on if the first target is on the screen and 33 to
 * 48 pixels away, else jumps.
 * HOW: The target must be in that very ring; one that is nearer does not count. Without a
 * target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstAt48(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring == RING_48;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:11D4 ActorScriptIfFirstAt64
 * WHAT IT DOES: Script command $46. Goes on if the first target is on the screen and 49 to
 * 64 pixels away, else jumps.
 * HOW: The target must be in that very ring; one that is nearer does not count. Without a
 * target on the screen it jumps. An actor 256 or more pixels away along one axis counts as
 * in the 64 pixel ring too.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstAt64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring == RING_64;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:11E9 ActorScriptIfFirstWithin32
 * WHAT IT DOES: Script command $4C. Goes on if the first target is on the screen and within
 * 32 pixels, else jumps.
 * HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstWithin32(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring <= RING_32;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:1200 ActorScriptIfFirstWithin48
 * WHAT IT DOES: Script command $51. Goes on if the first target is on the screen and within
 * 48 pixels, else jumps.
 * HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstWithin48(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring <= RING_48;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:1217 ActorScriptIfFirstWithin64
 * WHAT IT DOES: Script command $56. Goes on if the first target is on the screen and within
 * 64 pixels, else jumps.
 * HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
 * jumps. An actor 256 or more pixels away along one axis counts as in the 64 pixel ring
 * too.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstWithin64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring <= RING_64;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:122E ActorScriptIfFirstAnywhere
 * WHAT IT DOES: Script command $59. Goes on if the first target is on the screen, else
 * jumps.
 * HOW: No distance fails the test, so only a missing target makes it jump.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstAnywhere(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring <= RING_FAR;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:1245 ActorScriptIfFirstBeyond64
 * WHAT IT DOES: Script command $5A. Goes on if the first target is on the screen and more
 * than 64 pixels away, else jumps.
 * HOW: The two outer rings share the bit tested. One 256 or more pixels away along one axis
 * does not count: the distance routine calls it 64. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfFirstBeyond64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetFirst(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = (ring & RING_96) != 0;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:125A ActorScriptIfSecondAnywhere
 * WHAT IT DOES: Script command $5B. Goes on if the second target is on the screen, else
 * jumps.
 * HOW: No distance fails the test, so only a missing target makes it jump.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondAnywhere(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring <= RING_FAR;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:1271 ActorScriptIfSecondBeyond64
 * WHAT IT DOES: Script command $5C. Goes on if the second target is on the screen and more
 * than 64 pixels away, else jumps.
 * HOW: The two outer rings share the bit tested. One 256 or more pixels away along one axis
 * does not count: the distance routine calls it 64. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondBeyond64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = (ring & RING_96) != 0;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:1286 ActorScriptIfSecondAt16
 * WHAT IT DOES: Script command $35. Goes on if the second target is on the screen and up to
 * 16 pixels away, else jumps.
 * HOW: The target must be in that very ring; one that is nearer does not count. Without a
 * target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondAt16(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring == RING_16;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:129B ActorScriptIfSecondAt32
 * WHAT IT DOES: Script command $3B. Goes on if the second target is on the screen and 17 to
 * 32 pixels away, else jumps.
 * HOW: The target must be in that very ring; one that is nearer does not count. Without a
 * target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondAt32(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring == RING_32;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:12B0 ActorScriptIfSecondAt48
 * WHAT IT DOES: Script command $41. Goes on if the second target is on the screen and 33 to
 * 48 pixels away, else jumps.
 * HOW: The target must be in that very ring; one that is nearer does not count. Without a
 * target on the screen it jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondAt48(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring == RING_48;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:12C5 ActorScriptIfSecondAt64
 * WHAT IT DOES: Script command $47. Goes on if the second target is on the screen and 49 to
 * 64 pixels away, else jumps.
 * HOW: The target must be in that very ring; one that is nearer does not count. Without a
 * target on the screen it jumps. An actor 256 or more pixels away along one axis counts as
 * in the 64 pixel ring too.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondAt64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring == RING_64;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:12DA ActorScriptIfSecondWithin32
 * WHAT IT DOES: Script command $4D. Goes on if the second target is on the screen and
 * within 32 pixels, else jumps.
 * HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondWithin32(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring <= RING_32;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:12F1 ActorScriptIfSecondWithin48
 * WHAT IT DOES: Script command $52. Goes on if the second target is on the screen and
 * within 48 pixels, else jumps.
 * HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
 * jumps.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondWithin48(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring <= RING_48;
    }
    return go_on_if(holds, actor);
}

/*
 * @routine C1:1308 ActorScriptIfSecondWithin64
 * WHAT IT DOES: Script command $57. Goes on if the second target is on the screen and
 * within 64 pixels, else jumps.
 * HOW: Rings nearer to the actor have smaller numbers. Without a target on the screen it
 * jumps. An actor 256 or more pixels away along one axis counts as in the 64 pixel ring
 * too.
 * WAITS: no.
 * Entry: a value the target's test hands on unread; the actor's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptIfSecondWithin64(u16 given, u16 actor)
{
    struct r_x16_z target = ActorTargetSecond(given, actor);
    bool holds = false;

    if (target.z) {
        u8 ring = ActorRangeTo(target.x, actor);
        holds = ring <= RING_64;
    }
    return go_on_if(holds, actor);
}
