/* Actor scripts: the four small counters each script has, half a byte apiece.
 * Counters 1 and 2 are the low and high half of $0146, 3 and 4 those of $0147.
 */
#include "som.h"

/* Puts a counter into the low half of its byte. */
static void put_low_half(u32 place, u8 value)
{
    u8 other = rd8(place) & 0xF0;

    wr8(place, other | (value & 0x0F));
}

/* Puts a counter into the high half of its byte. */
static void put_high_half(u32 place, u8 value)
{
    u8 other = rd8(place) & 0x0F;

    wr8(place, other | (u8)(value << 4));
}

/* Jumps when the counter is not zero, goes on behind the order when it is. */
static u16 jump_unless_zero(u16 actor, u8 counter)
{
    if (counter == 0) {
        return ActorScriptSkipJumpAt1(actor);
    }
    return ActorScriptJumpAt1(actor);
}

/* Jumps when the counter is zero, goes on behind the order when it is not. */
static u16 jump_if_zero(u16 actor, u8 counter)
{
    if (counter != 0) {
        return ActorScriptSkipJumpAt1(actor);
    }
    return ActorScriptJumpAt1(actor);
}

/*
 * @routine C1:00DB ActorScriptSpareCounter1
 * WHAT IT DOES: Reads a script's counter 1; nothing calls this copy.
 * HOW: The low half of the first counter byte.
 * WAITS: no.
 * Entry: the actor. Exit: nothing anybody takes.
 */
void ActorScriptSpareCounter1(u16 actor)
{
    (void)rd8(actor_script_counters + actor);
}

/*
 * @routine C1:00E9 ActorScriptSpareCounter2
 * WHAT IT DOES: Reads a script's counter 2; nothing calls this copy.
 * HOW: The high half of the first counter byte.
 * WAITS: no.
 * Entry: the actor. Exit: nothing anybody takes.
 */
void ActorScriptSpareCounter2(u16 actor)
{
    (void)rd8(actor_script_counters + actor);
}

/*
 * @routine C1:015B ActorScriptCounter1
 * WHAT IT DOES: Reads a script's counter 1.
 * HOW: The low half of the first counter byte.
 * WAITS: no.
 * Entry: the actor. Exit: the counter, 0 to 15.
 */
u8 ActorScriptCounter1(u16 actor)
{
    return rd8(actor_script_counters + actor) & 0x0F;
}

/*
 * @routine C1:0169 ActorScriptCounter2
 * WHAT IT DOES: Reads a script's counter 2.
 * HOW: The high half of the first counter byte.
 * WAITS: no.
 * Entry: the actor. Exit: the counter, 0 to 15.
 */
u8 ActorScriptCounter2(u16 actor)
{
    return rd8(actor_script_counters + actor) >> 4;
}

/*
 * @routine C1:0179 ActorScriptCounter3
 * WHAT IT DOES: Reads a script's counter 3.
 * HOW: The low half of the second counter byte.
 * WAITS: no.
 * Entry: the actor. Exit: the counter, 0 to 15.
 */
u8 ActorScriptCounter3(u16 actor)
{
    return rd8(actor_script_counters + 1 + actor) & 0x0F;
}

/*
 * @routine C1:0187 ActorScriptCounter4
 * WHAT IT DOES: Reads a script's counter 4.
 * HOW: The high half of the second counter byte.
 * WAITS: no.
 * Entry: the actor. Exit: the counter, 0 to 15.
 */
u8 ActorScriptCounter4(u16 actor)
{
    return rd8(actor_script_counters + 1 + actor) >> 4;
}

/*
 * @routine C1:0197 ActorScriptSetCounter1
 * WHAT IT DOES: Sets a script's counter 1.
 * HOW: Keeps the value's low half and leaves counter 2 alone.
 * WAITS: no.
 * Entry: the value, the actor. Exit: nothing.
 */
void ActorScriptSetCounter1(u8 value, u16 actor)
{
    put_low_half(actor_script_counters + actor, value);
}

/*
 * @routine C1:01AE ActorScriptSetCounter2
 * WHAT IT DOES: Sets a script's counter 2.
 * HOW: Keeps the value's low half and leaves counter 1 alone.
 * WAITS: no.
 * Entry: the value, the actor. Exit: nothing.
 */
void ActorScriptSetCounter2(u8 value, u16 actor)
{
    put_high_half(actor_script_counters + actor, value);
}

/*
 * @routine C1:01C7 ActorScriptSetCounter3
 * WHAT IT DOES: Sets a script's counter 3.
 * HOW: Keeps the value's low half and leaves counter 4 alone.
 * WAITS: no.
 * Entry: the value, the actor. Exit: nothing.
 */
void ActorScriptSetCounter3(u8 value, u16 actor)
{
    put_low_half(actor_script_counters + 1 + actor, value);
}

/*
 * @routine C1:01DE ActorScriptSetCounter4
 * WHAT IT DOES: Sets a script's counter 4.
 * HOW: Keeps the value's low half and leaves counter 3 alone.
 * WAITS: no.
 * Entry: the value, the actor. Exit: nothing.
 */
void ActorScriptSetCounter4(u8 value, u16 actor)
{
    put_high_half(actor_script_counters + 1 + actor, value);
}

/*
 * @routine C1:05DA ActorScriptCounter1Up
 * WHAT IT DOES: Script order 26: counts counter 1 up.
 * HOW: 15 is followed by 0.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter1Up(u16 actor)
{
    u8 counter = ActorScriptCounter1(actor);

    ActorScriptSetCounter1((u8)(counter + 1), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:05E4 ActorScriptCounter2Up
 * WHAT IT DOES: Script order 27: counts counter 2 up.
 * HOW: 15 is followed by 0.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter2Up(u16 actor)
{
    u8 counter = ActorScriptCounter2(actor);

    ActorScriptSetCounter2((u8)(counter + 1), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:05EE ActorScriptCounter3Up
 * WHAT IT DOES: Script order 28: counts counter 3 up.
 * HOW: 15 is followed by 0.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter3Up(u16 actor)
{
    u8 counter = ActorScriptCounter3(actor);

    ActorScriptSetCounter3((u8)(counter + 1), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:05F8 ActorScriptCounter4Up
 * WHAT IT DOES: Script order 29: counts counter 4 up.
 * HOW: 15 is followed by 0.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter4Up(u16 actor)
{
    u8 counter = ActorScriptCounter4(actor);

    ActorScriptSetCounter4((u8)(counter + 1), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:0602 ActorScriptCounter1Down
 * WHAT IT DOES: Script order 30: counts counter 1 down.
 * HOW: 0 is followed by 15.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter1Down(u16 actor)
{
    u8 counter = ActorScriptCounter1(actor);

    ActorScriptSetCounter1((u8)(counter - 1), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:060C ActorScriptCounter2Down
 * WHAT IT DOES: Script order 31: counts counter 2 down.
 * HOW: 0 is followed by 15.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter2Down(u16 actor)
{
    u8 counter = ActorScriptCounter2(actor);

    ActorScriptSetCounter2((u8)(counter - 1), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:0616 ActorScriptCounter3Down
 * WHAT IT DOES: Script order 32: counts counter 3 down.
 * HOW: 0 is followed by 15.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter3Down(u16 actor)
{
    u8 counter = ActorScriptCounter3(actor);

    ActorScriptSetCounter3((u8)(counter - 1), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:0620 ActorScriptCounter4Down
 * WHAT IT DOES: Script order 33: counts counter 4 down.
 * HOW: 0 is followed by 15.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter4Down(u16 actor)
{
    u8 counter = ActorScriptCounter4(actor);

    ActorScriptSetCounter4((u8)(counter - 1), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:062A ActorScriptCounter1To2
 * WHAT IT DOES: Script order 34: copies counter 1 to counter 2.
 * HOW: One read, one set.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter1To2(u16 actor)
{
    ActorScriptSetCounter2(ActorScriptCounter1(actor), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:0633 ActorScriptCounter1To3
 * WHAT IT DOES: Script order 35: copies counter 1 to counter 3.
 * HOW: One read, one set.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter1To3(u16 actor)
{
    ActorScriptSetCounter3(ActorScriptCounter1(actor), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:063C ActorScriptCounter1To4
 * WHAT IT DOES: Script order 36: copies counter 1 to counter 4.
 * HOW: One read, one set.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptCounter1To4(u16 actor)
{
    ActorScriptSetCounter4(ActorScriptCounter1(actor), actor);
    return ActorScriptAdvance1(actor);
}

/*
 * @routine C1:0645 ActorScriptJumpCounter1Set
 * WHAT IT DOES: Script order 2: jumps when counter 1 is not zero.
 * HOW: The jump distance follows the order.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpCounter1Set(u16 actor)
{
    return jump_unless_zero(actor, ActorScriptCounter1(actor));
}

/*
 * @routine C1:0655 ActorScriptJumpCounter2Set
 * WHAT IT DOES: Script order 3: jumps when counter 2 is not zero.
 * HOW: The jump distance follows the order.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpCounter2Set(u16 actor)
{
    return jump_unless_zero(actor, ActorScriptCounter2(actor));
}

/*
 * @routine C1:0665 ActorScriptJumpCounter3Set
 * WHAT IT DOES: Script order 4: jumps when counter 3 is not zero.
 * HOW: The jump distance follows the order.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpCounter3Set(u16 actor)
{
    return jump_unless_zero(actor, ActorScriptCounter3(actor));
}

/*
 * @routine C1:0675 ActorScriptJumpCounter4Set
 * WHAT IT DOES: Script order 5: jumps when counter 4 is not zero.
 * HOW: The jump distance follows the order.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpCounter4Set(u16 actor)
{
    return jump_unless_zero(actor, ActorScriptCounter4(actor));
}

/*
 * @routine C1:0685 ActorScriptJumpCounter1Zero
 * WHAT IT DOES: Script order 6: jumps when counter 1 is zero.
 * HOW: The jump distance follows the order.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpCounter1Zero(u16 actor)
{
    return jump_if_zero(actor, ActorScriptCounter1(actor));
}

/*
 * @routine C1:0695 ActorScriptJumpCounter2Zero
 * WHAT IT DOES: Script order 7: jumps when counter 2 is zero.
 * HOW: The jump distance follows the order.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpCounter2Zero(u16 actor)
{
    return jump_if_zero(actor, ActorScriptCounter2(actor));
}

/*
 * @routine C1:06A5 ActorScriptJumpCounter3Zero
 * WHAT IT DOES: Script order 8: jumps when counter 3 is zero.
 * HOW: The jump distance follows the order.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpCounter3Zero(u16 actor)
{
    return jump_if_zero(actor, ActorScriptCounter3(actor));
}

/*
 * @routine C1:06B5 ActorScriptJumpCounter4Zero
 * WHAT IT DOES: Script order 9: jumps when counter 4 is zero.
 * HOW: The jump distance follows the order.
 * WAITS: no.
 * Entry: the actor. Exit: $FFFF, go on.
 */
u16 ActorScriptJumpCounter4Zero(u16 actor)
{
    return jump_if_zero(actor, ActorScriptCounter4(actor));
}
