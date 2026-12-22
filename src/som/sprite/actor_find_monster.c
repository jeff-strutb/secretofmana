/* Actor scripts: is a monster at some distance, and how many are there? */
#include "som.h"

enum { MONSTERS = 0xE600, MONSTER_COUNT = 3, RECORD_SIZE = 0x200, NOBODY = 0xFF };

/* The steps in which ActorRangeTo gives a distance, by its greatest number of dots. */
enum { ANY_NEARER = 0x00, UP_TO_16 = 0x01, UP_TO_32 = 0x02, UP_TO_48 = 0x04, UP_TO_64 = 0x08 };

/* The number of the first monster whose distance lies between two steps. */
static u8 monster_at_range(u16 self, u8 nearest, u8 farthest)
{
    u16 other = MONSTERS;

    for (int left = MONSTER_COUNT; left > 0; left--) {
        if (!ActorIsNoMonsterTarget(other, self)) {
            u8 range = ActorRangeTo(other, self);

            if (range >= nearest && range <= farthest) {
                return ActorNumber(other);
            }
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
 * @routine C1:0AEC ActorFindMonsterAt16
 * WHAT IT DOES: Looks for a monster 16 dots away or less.
 * HOW: The first of the three who can be a target and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the monster's number, $FF for nobody.
 */
u8 ActorFindMonsterAt16(u16 self)
{
    return monster_at_range(self, UP_TO_16, UP_TO_16);
}

/*
 * @routine C1:0B23 ActorScriptIfMonsterAt16
 * WHAT IT DOES: Script order 50: goes on when a monster is 16 dots away or less.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfMonsterAt16(u16 self)
{
    return jump_if_nobody(self, ActorFindMonsterAt16(self));
}

/*
 * @routine C1:0B33 ActorFindMonsterAt32
 * WHAT IT DOES: Looks for a monster more than 16 and up to 32 dots away.
 * HOW: The first of the three who can be a target and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the monster's number, $FF for nobody.
 */
u8 ActorFindMonsterAt32(u16 self)
{
    return monster_at_range(self, UP_TO_32, UP_TO_32);
}

/*
 * @routine C1:0B6A ActorScriptIfMonsterAt32
 * WHAT IT DOES: Script order 56: goes on when a monster is more than 16 and up to 32 dots away.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfMonsterAt32(u16 self)
{
    return jump_if_nobody(self, ActorFindMonsterAt32(self));
}

/*
 * @routine C1:0B7A ActorFindMonsterAt48
 * WHAT IT DOES: Looks for a monster more than 32 and up to 48 dots away.
 * HOW: The first of the three who can be a target and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the monster's number, $FF for nobody.
 */
u8 ActorFindMonsterAt48(u16 self)
{
    return monster_at_range(self, UP_TO_48, UP_TO_48);
}

/*
 * @routine C1:0BB1 ActorScriptIfMonsterAt48
 * WHAT IT DOES: Script order 62: goes on when a monster is more than 32 and up to 48 dots away.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfMonsterAt48(u16 self)
{
    return jump_if_nobody(self, ActorFindMonsterAt48(self));
}

/*
 * @routine C1:0BC1 ActorFindMonsterAt64
 * WHAT IT DOES: Looks for a monster more than 48 and up to 64 dots away.
 * HOW: The first of the three who can be a target and is at that step of distance.
 * WAITS: no.
 * Entry: the actor. Exit: the monster's number, $FF for nobody.
 */
u8 ActorFindMonsterAt64(u16 self)
{
    return monster_at_range(self, UP_TO_64, UP_TO_64);
}

/*
 * @routine C1:0BF8 ActorScriptIfMonsterAt64
 * WHAT IT DOES: Script order 68: goes on when a monster is more than 48 and up to 64 dots away.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfMonsterAt64(u16 self)
{
    return jump_if_nobody(self, ActorFindMonsterAt64(self));
}

/*
 * @routine C1:0C08 ActorFindMonsterWithin32
 * WHAT IT DOES: Looks for a monster 32 dots away or less.
 * HOW: The first of the three who can be a target and is at that step of distance or a
 * nearer one.
 * WAITS: no.
 * Entry: the actor. Exit: the monster's number, $FF for nobody.
 */
u8 ActorFindMonsterWithin32(u16 self)
{
    return monster_at_range(self, ANY_NEARER, UP_TO_32);
}

/*
 * @routine C1:0C41 ActorScriptIfMonsterWithin32
 * WHAT IT DOES: Script order 74: goes on when a monster is 32 dots away or less.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfMonsterWithin32(u16 self)
{
    return jump_if_nobody(self, ActorFindMonsterWithin32(self));
}

/*
 * @routine C1:0C51 ActorFindMonsterWithin48
 * WHAT IT DOES: Looks for a monster 48 dots away or less.
 * HOW: The first of the three who can be a target and is at that step of distance or a
 * nearer one.
 * WAITS: no.
 * Entry: the actor. Exit: the monster's number, $FF for nobody.
 */
u8 ActorFindMonsterWithin48(u16 self)
{
    return monster_at_range(self, ANY_NEARER, UP_TO_48);
}

/*
 * @routine C1:0C8A ActorScriptIfMonsterWithin48
 * WHAT IT DOES: Script order 79: goes on when a monster is 48 dots away or less.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfMonsterWithin48(u16 self)
{
    return jump_if_nobody(self, ActorFindMonsterWithin48(self));
}

/*
 * @routine C1:0C9A ActorFindMonsterWithin64
 * WHAT IT DOES: Looks for a monster 64 dots away or less.
 * HOW: The first of the three who can be a target and is at that step of distance or a
 * nearer one.
 * WAITS: no.
 * Entry: the actor. Exit: the monster's number, $FF for nobody.
 */
u8 ActorFindMonsterWithin64(u16 self)
{
    return monster_at_range(self, ANY_NEARER, UP_TO_64);
}

/*
 * @routine C1:0CD3 ActorScriptIfMonsterWithin64
 * WHAT IT DOES: Script order 84: goes on when a monster is 64 dots away or less.
 * HOW: Jumps by the distance behind the order when nobody is.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfMonsterWithin64(u16 self)
{
    return jump_if_nobody(self, ActorFindMonsterWithin64(self));
}

/*
 * @routine C1:0CE3 ActorFindMonsterWithin96
 * WHAT IT DOES: Looks for a monster 96 dots away or less.
 * HOW: The comparison is one for numbers with a sign and looks at the overflow flag, which
 * a compare does not set: an original slip. The first monster is judged by whatever the
 * flag was before, and when it was set by the opposite of what is meant. Stepping to the
 * next record clears it, so the others are judged rightly.
 * WAITS: no.
 * Entry: the actor, the overflow flag. Exit: the monster's number, $FF for nobody.
 */
u8 ActorFindMonsterWithin96(u16 self, bool overflow)
{
    enum { FARTHER_THAN_96 = 0x20 };
    u16 other = MONSTERS;

    for (int left = MONSTER_COUNT; left > 0; left--) {
        if (!ActorIsNoMonsterTarget(other, self)) {
            u8 less = (u8)(ActorRangeTo(other, self) - FARTHER_THAN_96);
            bool below = less & 0x80;

            if (below != overflow) {
                return ActorNumber(other);
            }
        }
        other = (u16)(other + RECORD_SIZE);
        overflow = false;
    }
    return NOBODY;
}

/*
 * @routine C1:0D20 ActorScriptTargetMonster
 * WHAT IT DOES: Script order 214: makes a monster within 96 dots the first target the actor
 * remembers, and goes on.
 * HOW: Jumps by the distance behind the order when there is none; the target stays as it was.
 * WAITS: no.
 * Entry: the actor, the overflow flag for the search. Exit: $FFFF, go on.
 */
u16 ActorScriptTargetMonster(u16 self, bool overflow)
{
    u8 found = ActorFindMonsterWithin96(self, overflow);

    if (found == NOBODY) {
        return ActorScriptJumpAt1(self);
    }
    wr8(actor_first_target + self, found);
    return ActorScriptSkipJumpAt1(self);
}

/*
 * @routine C1:0D33 ActorCountMonsters
 * WHAT IT DOES: Counts the monsters on the screen.
 * HOW: Of the three records from $E600, those in use and within the screen.
 * WAITS: no.
 * Entry: a register that is only saved. Exit: 0 to 3.
 */
u8 ActorCountMonsters(u16 unused)
{
    u8 count = 0;
    u16 other = MONSTERS;

    (void)unused;
    for (int left = MONSTER_COUNT; left > 0; left--) {
        if (ActorIsOnScreen(other)) {
            count++;
        }
        other = (u16)(other + RECORD_SIZE);
    }
    return count;
}

/*
 * @routine C1:0D63 ActorScriptIfFewMonsters
 * WHAT IT DOES: Script order 245: goes on when no more monsters are on the screen than the
 * byte behind the order says.
 * HOW: Jumps when there are more; the jump distance follows that byte.
 * WAITS: no.
 * Entry: a register that is only handed on, the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptIfFewMonsters(u16 unused, u16 self)
{
    u8 count = ActorCountMonsters(unused);
    u16 pos = rd16(actor_script_pos + self);

    if (count > rd8(actor_script_byte_1 + pos)) {
        return ActorScriptJumpAt2(self);
    }
    return ActorScriptSkipJumpAt2(self);
}
