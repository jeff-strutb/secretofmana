/* Actor scripts: testing and changing any value in an actor's record. */
#include "som.h"

/* The first byte after the command says whose record is meant. Below ACTOR_SELF it is an
   actor's number; anything over ACTOR_SECOND is the table of the three heroes. */
enum { ACTOR_SELF = 0x80, ACTOR_FIRST = 0x81, ACTOR_SECOND = 0x82 };
enum { RECORDS = 0xE000, HERO_TABLE = 0xCA80 };

/* The place in the script of the command the actor is at. */
static u16 command_at(u16 actor)
{
    return rd16(actor_script_pos + actor);
}

/* After a test on a byte: one that holds steps over the jump that follows, one that does not
   takes it. The command has three bytes of its own before the jump. */
static u16 go_on_if(bool holds, u16 actor)
{
    return holds ? ActorScriptSkipJumpAt4(actor) : ActorScriptJumpAt4(actor);
}

/* The same after a test on a word, which has one byte more. */
static u16 go_on_if_word(bool holds, u16 actor)
{
    return holds ? ActorScriptSkipJumpAt5(actor) : ActorScriptJumpAt5(actor);
}

/*
 * @routine C1:1FEB ActorScriptFindValue
 * WHAT IT DOES: Finds the value a script command speaks of: a byte or a word in the second
 * part of an actor's record.
 * HOW: The first byte after the command names the actor: a number, $80 for the actor itself,
 * $81 and $82 for its two targets. Anything above means the table of the three heroes'
 * values, with a hero's number taken from the actor's own record. The second byte is the
 * offset. A target of $FF, nobody, is not caught: it counts as actor $7F.
 * WAITS: no.
 * Entry: X, saved and not used; the actor's record. Exit: the offset in bank $7E, to which
 * the user adds $0180.
 */
u16 ActorScriptFindValue(u16 given, u16 actor)
{
    u16 at = command_at(actor);
    u16 offset = rd16(actor_script_byte_2 + at) & 0x00FF;
    u8 whose = rd8(actor_script_byte_1 + at);
    u16 base;

    (void)given;
    if (whose == ACTOR_SELF) {
        base = actor;
    } else if (whose > ACTOR_SECOND) {
        base = (u16)(HERO_TABLE + ((actor & 0x0600) >> 9));
    } else {
        if (whose == ACTOR_FIRST) {
            whose = rd8(actor_first_target + actor);
        } else if (whose == ACTOR_SECOND) {
            whose = rd8(actor_second_target + actor);
        }
        base = (u16)(RECORDS + (LO(whose << 1) << 8));
    }
    return (u16)(base + offset);
}

/*
 * @routine C1:2042 ActorScriptIfBitsClear
 * WHAT IT DOES: Script command $2D. Tests that none of the bits in the script is set in a
 * byte of an actor's record.
 * HOW: If one is set, the script jumps.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfBitsClear(u16 given, u16 actor)
{
    u8 value = rd8(actor_kind + ActorScriptFindValue(given, actor));
    u16 at = command_at(actor);

    return go_on_if((value & rd8(actor_script_byte_3 + at)) == 0, actor);
}

/*
 * @routine C1:205A ActorScriptIfBitsSet
 * WHAT IT DOES: Script command $2E. Tests that one of the bits in the script is set in a byte
 * of an actor's record.
 * HOW: If none is set, the script jumps.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfBitsSet(u16 given, u16 actor)
{
    u8 value = rd8(actor_kind + ActorScriptFindValue(given, actor));
    u16 at = command_at(actor);

    return go_on_if((value & rd8(actor_script_byte_3 + at)) != 0, actor);
}

/*
 * @routine C1:2072 ActorScriptIfAtLeast
 * WHAT IT DOES: Script command $2F. Tests that a byte of an actor's record is not below the
 * number in the script.
 * HOW: If it is below, the script jumps.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfAtLeast(u16 given, u16 actor)
{
    u8 value = rd8(actor_kind + ActorScriptFindValue(given, actor));
    u16 at = command_at(actor);

    return go_on_if(value >= rd8(actor_script_byte_3 + at), actor);
}

/*
 * @routine C1:208A ActorScriptIfAtMost
 * WHAT IT DOES: Script command $30. Tests that a byte of an actor's record is not above the
 * number in the script.
 * HOW: If it is above, the script jumps.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfAtMost(u16 given, u16 actor)
{
    u8 value = rd8(actor_kind + ActorScriptFindValue(given, actor));
    u16 at = command_at(actor);

    return go_on_if(value <= rd8(actor_script_byte_3 + at), actor);
}

/*
 * @routine C1:20A4 ActorScriptIfWordBitsClear
 * WHAT IT DOES: Script command $BA. Tests that none of the bits in the script is set in a
 * word of an actor's record.
 * HOW: If one is set, the script jumps.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfWordBitsClear(u16 given, u16 actor)
{
    u16 value = rd16(actor_kind + ActorScriptFindValue(given, actor));
    u16 at = command_at(actor);

    return go_on_if_word((value & rd16(actor_script_byte_3 + at)) == 0, actor);
}

/*
 * @routine C1:20BE ActorScriptIfWordBitsSet
 * WHAT IT DOES: Script command $BB. Tests that one of the bits in the script is set in a word
 * of an actor's record.
 * HOW: If none is set, the script jumps.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfWordBitsSet(u16 given, u16 actor)
{
    u16 value = rd16(actor_kind + ActorScriptFindValue(given, actor));
    u16 at = command_at(actor);

    return go_on_if_word((value & rd16(actor_script_byte_3 + at)) != 0, actor);
}

/*
 * @routine C1:20D8 ActorScriptIfWordAtLeast
 * WHAT IT DOES: Script command $BC. Tests that a word of an actor's record is not below the
 * number in the script.
 * HOW: If it is below, the script jumps.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfWordAtLeast(u16 given, u16 actor)
{
    u16 value = rd16(actor_kind + ActorScriptFindValue(given, actor));
    u16 at = command_at(actor);

    return go_on_if_word(value >= rd16(actor_script_byte_3 + at), actor);
}

/*
 * @routine C1:20F2 ActorScriptIfWordAtMost
 * WHAT IT DOES: Script command $BD. Tests that a word of an actor's record is not above the
 * number in the script.
 * HOW: If it is above, the script jumps.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on.
 */
u16 ActorScriptIfWordAtMost(u16 given, u16 actor)
{
    u16 value = rd16(actor_kind + ActorScriptFindValue(given, actor));
    u16 at = command_at(actor);

    return go_on_if_word(value <= rd16(actor_script_byte_3 + at), actor);
}

/*
 * @routine C1:210E ActorScriptSetBits
 * WHAT IT DOES: Script command $DA. Sets the bits in the script in a byte of an actor's
 * record.
 * HOW: Reads, joins and writes back.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on with its next
 * command.
 */
u16 ActorScriptSetBits(u16 given, u16 actor)
{
    u16 place = ActorScriptFindValue(given, actor);
    u8 value = rd8(actor_kind + place);
    u16 at = command_at(actor);

    wr8(actor_kind + place, value | rd8(actor_script_byte_3 + at));
    return ActorScriptAdvance4(actor);
}

/*
 * @routine C1:2124 ActorScriptKeepBits
 * WHAT IT DOES: Script command $DB. Clears every bit of a byte in an actor's record that is
 * not set in the script's number.
 * HOW: Reads, masks and writes back.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on with its next
 * command.
 */
u16 ActorScriptKeepBits(u16 given, u16 actor)
{
    u16 place = ActorScriptFindValue(given, actor);
    u8 value = rd8(actor_kind + place);
    u16 at = command_at(actor);

    wr8(actor_kind + place, value & rd8(actor_script_byte_3 + at));
    return ActorScriptAdvance4(actor);
}

/*
 * @routine C1:213A ActorScriptSetValue
 * WHAT IT DOES: Script command $DC. Puts the number in the script into a byte of an actor's
 * record.
 * HOW: Finds the byte and stores.
 * WAITS: no.
 * Entry: X, not used; the actor's record. Exit: $FFFF, the script goes on with its next
 * command.
 */
u16 ActorScriptSetValue(u16 given, u16 actor)
{
    u16 place = ActorScriptFindValue(given, actor);
    u16 at = command_at(actor);

    wr8(actor_kind + place, rd8(actor_script_byte_3 + at));
    return ActorScriptAdvance4(actor);
}
