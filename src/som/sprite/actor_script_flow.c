/* Actor scripts: moving on in a script, its jumps, its calls and its end.
 *
 * An actor's record is $200 bytes at $7E:E000 and up. A script is a row of
 * orders at D0:4F15; the actor keeps the offset of the order it is at. An
 * order's routine hands back a low byte of $FF to go on with the next order at
 * once and of 0 to stop for this time.
 */
#include "som.h"

enum {
    GO_ON = 0xFFFF,
    STOP = 0,
    STACK = 0x0150,         /* the script's return offsets, in the actor's record */
    STACK_DEPTH = 16
};

/* Moves an actor's script on by a number of bytes. */
static void advance(u16 actor, u16 bytes)
{
    u16 pos = rd16(actor_script_pos + actor);

    wr16(actor_script_pos + actor, (u16)(pos + bytes));
}

/* The offset of a byte that follows the order the actor is at. */
static u16 operand(u16 actor, u16 which)
{
    return (u16)(rd16(actor_script_pos + actor) + which);
}

/*
 * @routine C1:0091 ActorScriptSpareAdvanceStop
 * WHAT IT DOES: Moves a script on by a given number of bytes; nothing calls this copy.
 * HOW: Adds the number to the script's offset.
 * WAITS: no.
 * Entry: the number of bytes, the actor. Exit: nothing.
 */
void ActorScriptSpareAdvanceStop(u8 bytes, u16 actor)
{
    advance(actor, bytes);
}

/*
 * @routine C1:00A1 ActorScriptSpareAdvance1
 * WHAT IT DOES: Moves a script on by one byte; nothing calls this copy.
 * HOW: Counts the script's offset up.
 * WAITS: no.
 * Entry: the actor. Exit: nothing.
 */
void ActorScriptSpareAdvance1(u16 actor)
{
    inc16(actor_script_pos + actor);
}

/*
 * @routine C1:00AB ActorScriptSpareAdvance2
 * WHAT IT DOES: Moves a script on by two bytes; nothing calls this copy.
 * HOW: Adds to the script's offset.
 * WAITS: no.
 * Entry: the actor. Exit: nothing.
 */
void ActorScriptSpareAdvance2(u16 actor)
{
    advance(actor, 2);
}

/*
 * @routine C1:00BB ActorScriptSpareAdvance3
 * WHAT IT DOES: Moves a script on by three bytes; nothing calls this copy.
 * HOW: Adds to the script's offset.
 * WAITS: no.
 * Entry: the actor. Exit: nothing.
 */
void ActorScriptSpareAdvance3(u16 actor)
{
    advance(actor, 3);
}

/*
 * @routine C1:00CB ActorScriptSpareAdvance4
 * WHAT IT DOES: Moves a script on by four bytes; nothing calls this copy.
 * HOW: Adds to the script's offset.
 * WAITS: no.
 * Entry: the actor. Exit: nothing.
 */
void ActorScriptSpareAdvance4(u16 actor)
{
    advance(actor, 4);
}

/*
 * @routine C1:0100 ActorScriptRestart
 * WHAT IT DOES: Starts the actor's script from its beginning and lets the actor do nothing
 * this time.
 * HOW: Has the script set up again for the actor's kind and clears its present action. It
 * serves script orders 125 to 139, and a call or a return that goes too deep.
 * WAITS: no.
 * Entry: a word of which nothing is really used, the actor. Exit: low byte 0, stop; the
 * high byte is that of the setting up.
 */
u16 ActorScriptRestart(u16 word, u16 actor)
{
    u8 kind = rd8(actor_kind + actor);
    struct r_a16_y16 set_up = ActorScriptRestartKind((u16)((word & 0xFF00) | kind), actor);

    wr8(actor_order + actor, 0);
    return set_up.a & 0xFF00;
}

/*
 * @routine C1:0111 ActorScriptAdvanceStop
 * WHAT IT DOES: Moves a script on by a given number of bytes and stops it for this time.
 * HOW: Adds the number to the script's offset.
 * WAITS: no.
 * Entry: the number of bytes, the actor. Exit: 0, stop.
 */
u16 ActorScriptAdvanceStop(u8 bytes, u16 actor)
{
    advance(actor, bytes);
    return STOP;
}

/*
 * @routine C1:0121 ActorScriptAdvance1
 * WHAT IT DOES: Goes on behind an order of one byte.
 * HOW: Counts the script's offset up.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptAdvance1(u16 actor)
{
    inc16(actor_script_pos + actor);
    return GO_ON;
}

/*
 * @routine C1:012B ActorScriptAdvance2
 * WHAT IT DOES: Goes on behind an order of two bytes.
 * HOW: Adds to the script's offset.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptAdvance2(u16 actor)
{
    advance(actor, 2);
    return GO_ON;
}

/*
 * @routine C1:013B ActorScriptAdvance3
 * WHAT IT DOES: Goes on behind an order of three bytes; nothing calls it.
 * HOW: Adds to the script's offset.
 * WAITS: no.
 * Entry: the actor. Exit: nothing.
 */
void ActorScriptAdvance3(u16 actor)
{
    advance(actor, 3);
}

/*
 * @routine C1:014B ActorScriptAdvance4
 * WHAT IT DOES: Goes on behind an order of four bytes.
 * HOW: Adds to the script's offset.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptAdvance4(u16 actor)
{
    advance(actor, 4);
    return GO_ON;
}

/*
 * @routine C1:01F7 ActorScriptSkipJump
 * WHAT IT DOES: Goes on behind a jump distance that is not wanted.
 * HOW: A distance is one byte long when its top bit is set, otherwise two.
 * WAITS: no.
 * Entry: the distance's offset in the scripts, the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptSkipJump(u16 distance, u16 actor)
{
    u8 first = rd8(actor_scripts + distance);

    wr16(actor_script_pos + actor, (u16)(distance + (first & 0x80 ? 1 : 2)));
    return GO_ON;
}

/*
 * @routine C1:0213 ActorScriptSkipJumpAt1
 * WHAT IT DOES: Does not jump: goes on behind an order whose jump distance follows at once.
 * HOW: Skips the distance at byte 1.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptSkipJumpAt1(u16 actor)
{
    return ActorScriptSkipJump(operand(actor, 1), actor);
}

/*
 * @routine C1:021B ActorScriptSkipJumpAt2
 * WHAT IT DOES: Does not jump: goes on behind an order with one byte before its jump distance.
 * HOW: Skips the distance at byte 2.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptSkipJumpAt2(u16 actor)
{
    return ActorScriptSkipJump(operand(actor, 2), actor);
}

/*
 * @routine C1:0224 ActorScriptSkipJumpAt3
 * WHAT IT DOES: Goes on behind an order with two bytes before its jump distance; nothing
 * calls it.
 * HOW: Skips the distance at byte 3.
 * WAITS: no.
 * Entry: the actor. Exit: nothing.
 */
void ActorScriptSkipJumpAt3(u16 actor)
{
    (void)ActorScriptSkipJump(operand(actor, 3), actor);
}

/*
 * @routine C1:022E ActorScriptSkipJumpAt4
 * WHAT IT DOES: Does not jump: goes on behind an order with three bytes before its jump
 * distance.
 * HOW: Skips the distance at byte 4.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptSkipJumpAt4(u16 actor)
{
    return ActorScriptSkipJump(operand(actor, 4), actor);
}

/*
 * @routine C1:0239 ActorScriptSkipJumpAt5
 * WHAT IT DOES: Does not jump: goes on behind an order with four bytes before its jump
 * distance.
 * HOW: Skips the distance at byte 5.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptSkipJumpAt5(u16 actor)
{
    return ActorScriptSkipJump(operand(actor, 5), actor);
}

/*
 * @routine C1:0245 ActorScriptTakeJump
 * WHAT IT DOES: Jumps in a script by the distance written at a given place.
 * HOW: The distance counts from the byte behind it. With the top bit set it is one byte
 * holding seven bits with a sign, otherwise two bytes, the high one first, holding fifteen
 * bits with a sign.
 * WAITS: no.
 * Entry: the distance's offset in the scripts, the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptTakeJump(u16 distance, u16 actor)
{
    u16 both = rd16(actor_scripts + distance);
    u8 first = LO(both);
    u8 second = HI(both);
    u16 last = distance;
    u16 jump;

    if (first & 0x80) {
        jump = first & 0x40 ? W(0xFF, first) : first & 0x7F;
    } else {
        last = (u16)(distance + 1);
        jump = W(first & 0x40 ? first | 0x80 : first, second);
    }
    wr16(actor_script_pos + actor, (u16)(jump + 1 + last));
    return GO_ON;
}

/*
 * @routine C1:0285 ActorScriptJumpAt1
 * WHAT IT DOES: Jumps by the distance that follows the order at once.
 * HOW: Takes the distance at byte 1. It is script order 1 by itself, and the end of many others.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpAt1(u16 actor)
{
    return ActorScriptTakeJump(operand(actor, 1), actor);
}

/*
 * @routine C1:028D ActorScriptJumpAt2
 * WHAT IT DOES: Jumps in an order with one byte before its jump distance.
 * HOW: Takes the distance at byte 2.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpAt2(u16 actor)
{
    return ActorScriptTakeJump(operand(actor, 2), actor);
}

/*
 * @routine C1:0296 ActorScriptJumpAt3
 * WHAT IT DOES: Jumps in an order with two bytes before its jump distance; nothing calls it.
 * HOW: Takes the distance at byte 3.
 * WAITS: no.
 * Entry: the actor. Exit: nothing.
 */
void ActorScriptJumpAt3(u16 actor)
{
    (void)ActorScriptTakeJump(operand(actor, 3), actor);
}

/*
 * @routine C1:02A0 ActorScriptJumpAt4
 * WHAT IT DOES: Jumps in an order with three bytes before its jump distance.
 * HOW: Takes the distance at byte 4.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpAt4(u16 actor)
{
    return ActorScriptTakeJump(operand(actor, 4), actor);
}

/*
 * @routine C1:02AB ActorScriptJumpAt5
 * WHAT IT DOES: Jumps in an order with four bytes before its jump distance.
 * HOW: Takes the distance at byte 5.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpAt5(u16 actor)
{
    return ActorScriptTakeJump(operand(actor, 5), actor);
}

/*
 * @routine C1:02B7 ActorScriptCall
 * WHAT IT DOES: Script order 255: calls another piece of script.
 * HOW: The offset behind the order's three bytes goes on the actor's own stack of 16 and the
 * script goes on at the offset in the order, written high byte first. The stack's last place
 * may be filled but not kept: a call that deep starts the script from its beginning.
 * WAITS: no.
 * Entry: a register that is only saved, the actor. Exit: low byte $FF, go on, or 0, stop.
 */
u16 ActorScriptCall(u16 unused, u16 actor)
{
    u16 slot = (u16)(STACK + (u8)(rd16(actor_script_depth + actor) << 1));
    u16 pos = rd16(actor_script_pos + actor);
    u16 order;
    u16 target;
    u8 depth;

    (void)unused;
    wr16(AT(0x7E, slot) + actor, (u16)(pos + 3));
    order = rd16(actor_script_byte_1 + pos);
    target = W(LO(order), HI(order));
    wr16(actor_script_pos + actor, target);
    depth = (u8)(rd8(actor_script_depth + actor) + 1);
    if (depth >= STACK_DEPTH) {
        return ActorScriptRestart(W(HI(target), depth), actor);
    }
    wr8(actor_script_depth + actor, depth);
    return W(HI(target), LO(GO_ON));
}

/*
 * @routine C1:02F8 ActorScriptReturn
 * WHAT IT DOES: Script order 0: goes back behind the call that led here.
 * HOW: Takes the last offset off the actor's own stack. With nothing on it the script starts
 * from its beginning. The original then hands on a word whose high byte is left over from
 * its stack pointer; nobody uses it, and it is 0 here.
 * WAITS: no.
 * Entry: a register that is only saved, the actor. Exit: low byte $FF, go on, or 0, stop.
 */
u16 ActorScriptReturn(u16 unused, u16 actor)
{
    u8 depth = (u8)(rd8(actor_script_depth + actor) - 1);
    u16 slot;
    u16 back;

    (void)unused;
    if (depth >= STACK_DEPTH) {
        return ActorScriptRestart(depth, actor);
    }
    wr8(actor_script_depth + actor, depth);
    slot = (u16)(STACK + (u8)(depth << 1));
    back = rd16(AT(0x7E, slot) + actor);
    wr16(actor_script_pos + actor, back);
    return GO_ON;
}
