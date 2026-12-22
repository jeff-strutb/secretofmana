/* Actor scripts: is a person (neither enemy nor hero) near the actor? */
#include "som.h"

enum { RECORDS = 0xE000, RECORD_SIZE = 0x200, ACTORS = 12, NOBODY = 0xFF };
/* What the distance routine answers: the ring of 16 pixels, up to so many pixels. */
enum { RING_32 = 2, RING_48 = 4, RING_64 = 8 };

/* A condition that holds steps over the jump written after it; one that does not takes it. */
static u16 go_on_if(bool holds, u16 actor)
{
    return holds ? ActorScriptSkipJumpAt1(actor) : ActorScriptJumpAt1(actor);
}

/* The first person in the ring, or in it or a nearer one. */
static u8 find_person(u16 actor, u8 ring, bool or_nearer)
{
    u16 person = RECORDS;

    for (int left = ACTORS; left > 0; left--) {
        if (ActorIsBystanderTarget(person, actor)) {
            u8 at = ActorRangeTo(person, actor);
            if (at == ring || (or_nearer && at < ring)) {
                return ActorNumber(person);
            }
        }
        person = (u16)(person + RECORD_SIZE);
    }
    return NOBODY;
}

/*
 * @routine C1:0E3F ActorScriptIfPersonAt48
 * WHAT IT DOES: Script command $3F. Goes on if a person stands 33 to 48 pixels away, else
 * jumps.
 * HOW: Asks the search that also picks targets, and only looks whether it found somebody.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfPersonAt48(u16 actor)
{
    return go_on_if(ActorFindBystanderAt48(actor) != NOBODY, actor);
}

/*
 * @routine C1:0E4F ActorScriptFindPersonAt64
 * WHAT IT DOES: Finds the first person 49 to 64 pixels from the actor: anybody on the
 * screen whose kind is $83 or more, so neither an enemy nor one of the three heroes.
 * HOW: Goes through all twelve records. The person must be in that very ring; one that is
 * nearer does not count. An actor 256 or more pixels away along one axis counts as in the
 * 64 pixel ring too.
 * WAITS: no.
 * Entry: the actor's record. Exit: the person's number, 0 to 11, or $FF for nobody.
 */
u8 ActorScriptFindPersonAt64(u16 actor)
{
    return find_person(actor, RING_64, false);
}

/*
 * @routine C1:0E86 ActorScriptIfPersonAt64
 * WHAT IT DOES: Script command $45. Goes on if a person stands 49 to 64 pixels away, else
 * jumps.
 * HOW: Asks the search that also picks targets, and only looks whether it found somebody.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfPersonAt64(u16 actor)
{
    return go_on_if(ActorScriptFindPersonAt64(actor) != NOBODY, actor);
}

/*
 * @routine C1:0E96 ActorScriptFindPersonWithin32
 * WHAT IT DOES: Finds the first person within 32 pixels from the actor: anybody on the
 * screen whose kind is $83 or more, so neither an enemy nor one of the three heroes.
 * HOW: Goes through all twelve records. The distance rings are numbered so that a smaller
 * number is nearer.
 * WAITS: no.
 * Entry: the actor's record. Exit: the person's number, 0 to 11, or $FF for nobody.
 */
u8 ActorScriptFindPersonWithin32(u16 actor)
{
    return find_person(actor, RING_32, true);
}

/*
 * @routine C1:0ECF ActorScriptIfPersonWithin32
 * WHAT IT DOES: Script command $4B. Goes on if a person stands within 32 pixels, else
 * jumps.
 * HOW: Asks the search that also picks targets, and only looks whether it found somebody.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfPersonWithin32(u16 actor)
{
    return go_on_if(ActorScriptFindPersonWithin32(actor) != NOBODY, actor);
}

/*
 * @routine C1:0EDF ActorScriptFindPersonWithin48
 * WHAT IT DOES: Finds the first person within 48 pixels from the actor: anybody on the
 * screen whose kind is $83 or more, so neither an enemy nor one of the three heroes.
 * HOW: Goes through all twelve records. The distance rings are numbered so that a smaller
 * number is nearer.
 * WAITS: no.
 * Entry: the actor's record. Exit: the person's number, 0 to 11, or $FF for nobody.
 */
u8 ActorScriptFindPersonWithin48(u16 actor)
{
    return find_person(actor, RING_48, true);
}

/*
 * @routine C1:0F18 ActorScriptIfPersonWithin48
 * WHAT IT DOES: Script command $50. Goes on if a person stands within 48 pixels, else
 * jumps.
 * HOW: Asks the search that also picks targets, and only looks whether it found somebody.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfPersonWithin48(u16 actor)
{
    return go_on_if(ActorScriptFindPersonWithin48(actor) != NOBODY, actor);
}

/*
 * @routine C1:0F28 ActorScriptFindPersonWithin64
 * WHAT IT DOES: Finds the first person within 64 pixels from the actor: anybody on the
 * screen whose kind is $83 or more, so neither an enemy nor one of the three heroes.
 * HOW: Goes through all twelve records. The distance rings are numbered so that a smaller
 * number is nearer. An actor 256 or more pixels away along one axis counts as in the 64
 * pixel ring too.
 * WAITS: no.
 * Entry: the actor's record. Exit: the person's number, 0 to 11, or $FF for nobody.
 */
u8 ActorScriptFindPersonWithin64(u16 actor)
{
    return find_person(actor, RING_64, true);
}

/*
 * @routine C1:0F61 ActorScriptIfPersonWithin64
 * WHAT IT DOES: Script command $55. Goes on if a person stands within 64 pixels, else
 * jumps.
 * HOW: Asks the search that also picks targets, and only looks whether it found somebody.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfPersonWithin64(u16 actor)
{
    return go_on_if(ActorScriptFindPersonWithin64(actor) != NOBODY, actor);
}
