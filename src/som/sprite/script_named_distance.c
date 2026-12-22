/* Actor scripts: how far away is an actor the script names by number? */
#include "som.h"

/* What the distance routine answers: the ring of 16 pixels, up to so many pixels. */
enum { RING_16 = 1, RING_32 = 2, RING_48 = 4, RING_64 = 8 };

/* The record of the actor whose number follows the script's command: $200 bytes each from $E000 on. */
static u16 named_actor(u16 actor)
{
    u8 number = rd8(actor_script_byte_1 + rd16(actor_script_pos + actor));

    return (u16)(W(number << 1, 0) + 0xE000);
}

static bool in_use(u16 record)
{
    return rd8(record_head + record) == 1;
}

/* A condition that holds steps over the jump written after it; one that does not takes it.
   These commands have a number of their own before the jump. */
static u16 go_on_if(bool holds, u16 actor)
{
    return holds ? ActorScriptSkipJumpAt2(actor) : ActorScriptJumpAt2(actor);
}

/*
 * @routine C1:1899 ActorScriptIfNamedAt16
 * WHAT IT DOES: Script command $36. Goes on if the actor whose number is in the script is
 * there and up to 16 pixels away, else jumps.
 * HOW: Asks only whether the record is in use, not whether it is on the screen. It must be
 * in that very ring.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfNamedAt16(u16 actor)
{
    u16 other = named_actor(actor);
    bool holds = in_use(other) && ActorRangeTo(other, actor) == RING_16;

    return go_on_if(holds, actor);
}

/*
 * @routine C1:18C4 ActorScriptIfNamedAt32
 * WHAT IT DOES: Script command $3C. Goes on if the actor whose number is in the script is
 * there and 17 to 32 pixels away, else jumps.
 * HOW: Asks only whether the record is in use, not whether it is on the screen. It must be
 * in that very ring.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfNamedAt32(u16 actor)
{
    u16 other = named_actor(actor);
    bool holds = in_use(other) && ActorRangeTo(other, actor) == RING_32;

    return go_on_if(holds, actor);
}

/*
 * @routine C1:18EF ActorScriptIfNamedAt48
 * WHAT IT DOES: Script command $42. Goes on if the actor whose number is in the script is
 * there and 33 to 48 pixels away, else jumps.
 * HOW: Asks only whether the record is in use, not whether it is on the screen. It must be
 * in that very ring.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfNamedAt48(u16 actor)
{
    u16 other = named_actor(actor);
    bool holds = in_use(other) && ActorRangeTo(other, actor) == RING_48;

    return go_on_if(holds, actor);
}

/*
 * @routine C1:191A ActorScriptIfNamedAt64
 * WHAT IT DOES: Script command $48. Goes on if the actor whose number is in the script is
 * there and 49 to 64 pixels away, else jumps.
 * HOW: Asks only whether the record is in use, not whether it is on the screen. An actor
 * 256 or more pixels away along one axis counts as in the 64 pixel ring too.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfNamedAt64(u16 actor)
{
    u16 other = named_actor(actor);
    bool holds = in_use(other) && ActorRangeTo(other, actor) == RING_64;

    return go_on_if(holds, actor);
}

/*
 * @routine C1:1945 ActorScriptIfNamedNotAt16
 * WHAT IT DOES: Goes on if the actor whose number is in the script is there and not up to
 * 16 pixels away, else jumps. No command of the script leads here.
 * HOW: The other way round of the test above; an actor that is not there makes it jump all
 * the same.
 * WAITS: no.
 * Entry: the actor's record. Exit: nothing anybody takes.
 */
void ActorScriptIfNamedNotAt16(u16 actor)
{
    u16 other = named_actor(actor);
    bool holds = in_use(other) && ActorRangeTo(other, actor) != RING_16;

    (void)go_on_if(holds, actor);
}

/*
 * @routine C1:1970 ActorScriptIfNamedNotAt32
 * WHAT IT DOES: Goes on if the actor whose number is in the script is there and not 17 to
 * 32 pixels away, else jumps. No command of the script leads here.
 * HOW: The other way round of the test above; an actor that is not there makes it jump all
 * the same.
 * WAITS: no.
 * Entry: the actor's record. Exit: nothing anybody takes.
 */
void ActorScriptIfNamedNotAt32(u16 actor)
{
    u16 other = named_actor(actor);
    bool holds = in_use(other) && ActorRangeTo(other, actor) != RING_32;

    (void)go_on_if(holds, actor);
}

/*
 * @routine C1:199B ActorScriptIfNamedNotAt48
 * WHAT IT DOES: Goes on if the actor whose number is in the script is there and not 33 to
 * 48 pixels away, else jumps. No command of the script leads here.
 * HOW: The other way round of the test above; an actor that is not there makes it jump all
 * the same.
 * WAITS: no.
 * Entry: the actor's record. Exit: nothing anybody takes.
 */
void ActorScriptIfNamedNotAt48(u16 actor)
{
    u16 other = named_actor(actor);
    bool holds = in_use(other) && ActorRangeTo(other, actor) != RING_48;

    (void)go_on_if(holds, actor);
}

/*
 * @routine C1:19C6 ActorScriptIfNamedNotAt64
 * WHAT IT DOES: Goes on if the actor whose number is in the script is there and not 49 to
 * 64 pixels away, else jumps. No command of the script leads here.
 * HOW: The other way round of the test above; an actor that is not there makes it jump all
 * the same. An actor 256 or more pixels away along one axis counts as in the 64 pixel ring
 * too.
 * WAITS: no.
 * Entry: the actor's record. Exit: nothing anybody takes.
 */
void ActorScriptIfNamedNotAt64(u16 actor)
{
    u16 other = named_actor(actor);
    bool holds = in_use(other) && ActorRangeTo(other, actor) != RING_64;

    (void)go_on_if(holds, actor);
}
