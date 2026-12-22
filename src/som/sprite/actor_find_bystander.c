/* Actor scripts: is somebody at some distance who is neither hero nor monster? */
#include "som.h"

enum { ALL_ACTORS = 0xE000, ACTOR_COUNT = 12, RECORD_SIZE = 0x200, NOBODY = 0xFF };

/* The steps in which ActorRangeTo gives a distance, by its greatest number of dots. */
enum { UP_TO_16 = 0x01, UP_TO_32 = 0x02, UP_TO_48 = 0x04 };

/* The number of the first bystander at one step of distance. */
static u8 bystander_at_range(u16 self, u8 range)
{
    u16 other = ALL_ACTORS;

    for (int left = ACTOR_COUNT; left > 0; left--) {
        if (ActorIsBystanderTarget(other, self) && ActorRangeTo(other, self) == range) {
            return ActorNumber(other);
        }
        other = (u16)(other + RECORD_SIZE);
    }
    return NOBODY;
}

/* Jumps when nobody was found, goes on behind the order when somebody was. */
static u16 jump_if_nobody(u16 self, u8 found)
{
    if (found == NOBODY) {
        return ActorScriptJumpAt1(self);
    }
    return ActorScriptSkipJumpAt1(self);
}

/*
 * @routine C1:0D7A ActorFindBystanderAt16
 * WHAT IT DOES: Looks for a bystander 16 dots away or less.
 * HOW: The first of all twelve actors who is one and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the number found, $FF for nobody.
 */
u8 ActorFindBystanderAt16(u16 self)
{
    return bystander_at_range(self, UP_TO_16);
}

/*
 * @routine C1:0DB1 ActorScriptIfBystanderAt16
 * WHAT IT DOES: Script order 51: goes on when a bystander is 16 dots away or less.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfBystanderAt16(u16 self)
{
    return jump_if_nobody(self, ActorFindBystanderAt16(self));
}

/*
 * @routine C1:0DC1 ActorFindBystanderAt32
 * WHAT IT DOES: Looks for a bystander more than 16 and up to 32 dots away.
 * HOW: The first of all twelve actors who is one and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the number found, $FF for nobody.
 */
u8 ActorFindBystanderAt32(u16 self)
{
    return bystander_at_range(self, UP_TO_32);
}

/*
 * @routine C1:0DF8 ActorScriptIfBystanderAt32
 * WHAT IT DOES: Script order 57: goes on when a bystander is more than 16 and up to 32 dots
 * away.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfBystanderAt32(u16 self)
{
    return jump_if_nobody(self, ActorFindBystanderAt32(self));
}

/*
 * @routine C1:0E08 ActorFindBystanderAt48
 * WHAT IT DOES: Looks for a bystander more than 32 and up to 48 dots away.
 * HOW: The first of all twelve actors who is one and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the number found, $FF for nobody.
 */
u8 ActorFindBystanderAt48(u16 self)
{
    return bystander_at_range(self, UP_TO_48);
}
