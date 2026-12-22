/* Actor scripts: the four small counters an actor's script can set and test. */
#include "som.h"

/* The byte after the script's command. */
static u8 operand(u16 actor)
{
    return rd8(actor_script_byte_1 + rd16(actor_script_pos + actor));
}

/* A condition that holds steps over the jump written after it; one that does not takes it.
   These commands have a number of their own before the jump. */
static u16 go_on_if(bool holds, u16 actor)
{
    return holds ? ActorScriptSkipJumpAt2(actor) : ActorScriptJumpAt2(actor);
}

/*
 * @routine C1:16B8 ActorScriptSetFirstCounter
 * WHAT IT DOES: Script command $25. Sets the first of the actor's four small counters to a
 * number in the script.
 * HOW: The counters are four bits each, so only the low half of the number is used.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSetFirstCounter(u16 actor)
{
    ActorScriptSetCounter1(LO(operand(actor) & 0x0F), actor);
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:16C7 ActorScriptSetSecondCounter
 * WHAT IT DOES: Script command $26. Sets the second of the actor's four small counters to a
 * number in the script.
 * HOW: The counters are four bits each, so only the low half of the number is used.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSetSecondCounter(u16 actor)
{
    ActorScriptSetCounter2(LO(operand(actor) & 0x0F), actor);
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:16D6 ActorScriptSetThirdCounter
 * WHAT IT DOES: Script command $27. Sets the third of the actor's four small counters to a
 * number in the script.
 * HOW: The counters are four bits each, so only the low half of the number is used.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSetThirdCounter(u16 actor)
{
    ActorScriptSetCounter3(LO(operand(actor) & 0x0F), actor);
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:16E5 ActorScriptSetFourthCounter
 * WHAT IT DOES: Script command $28. Sets the fourth of the actor's four small counters to a
 * number in the script.
 * HOW: The counters are four bits each, so only the low half of the number is used.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptSetFourthCounter(u16 actor)
{
    ActorScriptSetCounter4(LO(operand(actor) & 0x0F), actor);
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:16F4 ActorScriptRollCounter
 * WHAT IT DOES: Makes a random number from 0 up to the limit in the script, the limit
 * included.
 * HOW: Rolls 0 to 15 again and again until the number is not above the limit. A limit of 0
 * needs no roll.
 * WAITS: no.
 * Entry: the actor's record. Exit: the number.
 */
u8 ActorScriptRollCounter(u16 actor)
{
    u8 limit = operand(actor) & 0x0F;
    u8 roll = 0;

    if (limit != 0) {
        do {
            roll = SpriteRandom() & 0x0F;
        } while (roll > limit);
    }
    return roll;
}

/*
 * @routine C1:171D ActorScriptRollFirstCounter
 * WHAT IT DOES: Script command $29. Sets the first counter to a random number from 0 up to
 * the limit in the script.
 * HOW: Rolls, then stores.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptRollFirstCounter(u16 actor)
{
    ActorScriptSetCounter1(ActorScriptRollCounter(actor), actor);
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:1726 ActorScriptRollSecondCounter
 * WHAT IT DOES: Script command $2A. Sets the second counter to a random number from 0 up to
 * the limit in the script.
 * HOW: Rolls, then stores.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptRollSecondCounter(u16 actor)
{
    ActorScriptSetCounter2(ActorScriptRollCounter(actor), actor);
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:172F ActorScriptRollThirdCounter
 * WHAT IT DOES: Script command $2B. Sets the third counter to a random number from 0 up to
 * the limit in the script.
 * HOW: Rolls, then stores.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptRollThirdCounter(u16 actor)
{
    ActorScriptSetCounter3(ActorScriptRollCounter(actor), actor);
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:1738 ActorScriptRollFourthCounter
 * WHAT IT DOES: Script command $2C. Sets the fourth counter to a random number from 0 up to
 * the limit in the script.
 * HOW: Rolls, then stores.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptRollFourthCounter(u16 actor)
{
    ActorScriptSetCounter4(ActorScriptRollCounter(actor), actor);
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:1741 ActorScriptIfFirstCounterIs
 * WHAT IT DOES: Script command $0A. Goes on if the first counter equals the number in the
 * script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfFirstCounterIs(u16 actor)
{
    u8 counter = ActorScriptCounter1(actor);
    u8 number = operand(actor);

    return go_on_if(counter == number, actor);
}

/*
 * @routine C1:1756 ActorScriptIfSecondCounterIs
 * WHAT IT DOES: Script command $0B. Goes on if the second counter equals the number in the
 * script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfSecondCounterIs(u16 actor)
{
    u8 counter = ActorScriptCounter2(actor);
    u8 number = operand(actor);

    return go_on_if(counter == number, actor);
}

/*
 * @routine C1:176B ActorScriptIfThirdCounterIs
 * WHAT IT DOES: Script command $0C. Goes on if the third counter equals the number in the
 * script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfThirdCounterIs(u16 actor)
{
    u8 counter = ActorScriptCounter3(actor);
    u8 number = operand(actor);

    return go_on_if(counter == number, actor);
}

/*
 * @routine C1:1780 ActorScriptIfFourthCounterIs
 * WHAT IT DOES: Script command $0D. Goes on if the fourth counter equals the number in the
 * script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfFourthCounterIs(u16 actor)
{
    u8 counter = ActorScriptCounter4(actor);
    u8 number = operand(actor);

    return go_on_if(counter == number, actor);
}

/*
 * @routine C1:1795 ActorScriptIfFirstCounterIsNot
 * WHAT IT DOES: Script command $0E. Goes on if the first counter differs from the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfFirstCounterIsNot(u16 actor)
{
    u8 counter = ActorScriptCounter1(actor);
    u8 number = operand(actor);

    return go_on_if(counter != number, actor);
}

/*
 * @routine C1:17AA ActorScriptIfSecondCounterIsNot
 * WHAT IT DOES: Script command $0F. Goes on if the second counter differs from the number
 * in the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfSecondCounterIsNot(u16 actor)
{
    u8 counter = ActorScriptCounter2(actor);
    u8 number = operand(actor);

    return go_on_if(counter != number, actor);
}

/*
 * @routine C1:17BF ActorScriptIfThirdCounterIsNot
 * WHAT IT DOES: Script command $10. Goes on if the third counter differs from the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfThirdCounterIsNot(u16 actor)
{
    u8 counter = ActorScriptCounter3(actor);
    u8 number = operand(actor);

    return go_on_if(counter != number, actor);
}

/*
 * @routine C1:17D4 ActorScriptIfFourthCounterIsNot
 * WHAT IT DOES: Script command $11. Goes on if the fourth counter differs from the number
 * in the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfFourthCounterIsNot(u16 actor)
{
    u8 counter = ActorScriptCounter4(actor);
    u8 number = operand(actor);

    return go_on_if(counter != number, actor);
}

/*
 * @routine C1:17E9 ActorScriptIfFirstCounterAtMost
 * WHAT IT DOES: Script command $12. Goes on if the first counter is at most the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfFirstCounterAtMost(u16 actor)
{
    u8 counter = ActorScriptCounter1(actor);
    u8 number = operand(actor);

    return go_on_if(counter <= number, actor);
}

/*
 * @routine C1:1800 ActorScriptIfSecondCounterAtMost
 * WHAT IT DOES: Script command $13. Goes on if the second counter is at most the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfSecondCounterAtMost(u16 actor)
{
    u8 counter = ActorScriptCounter2(actor);
    u8 number = operand(actor);

    return go_on_if(counter <= number, actor);
}

/*
 * @routine C1:1817 ActorScriptIfThirdCounterAtMost
 * WHAT IT DOES: Script command $14. Goes on if the third counter is at most the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfThirdCounterAtMost(u16 actor)
{
    u8 counter = ActorScriptCounter3(actor);
    u8 number = operand(actor);

    return go_on_if(counter <= number, actor);
}

/*
 * @routine C1:182E ActorScriptIfFourthCounterAtMost
 * WHAT IT DOES: Script command $15. Goes on if the fourth counter is at most the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfFourthCounterAtMost(u16 actor)
{
    u8 counter = ActorScriptCounter4(actor);
    u8 number = operand(actor);

    return go_on_if(counter <= number, actor);
}

/*
 * @routine C1:1845 ActorScriptIfFirstCounterAtLeast
 * WHAT IT DOES: Script command $16. Goes on if the first counter is at least the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfFirstCounterAtLeast(u16 actor)
{
    u8 counter = ActorScriptCounter1(actor);
    u8 number = operand(actor);

    return go_on_if(counter >= number, actor);
}

/*
 * @routine C1:185A ActorScriptIfSecondCounterAtLeast
 * WHAT IT DOES: Script command $17. Goes on if the second counter is at least the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfSecondCounterAtLeast(u16 actor)
{
    u8 counter = ActorScriptCounter2(actor);
    u8 number = operand(actor);

    return go_on_if(counter >= number, actor);
}

/*
 * @routine C1:186F ActorScriptIfThirdCounterAtLeast
 * WHAT IT DOES: Script command $18. Goes on if the third counter is at least the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfThirdCounterAtLeast(u16 actor)
{
    u8 counter = ActorScriptCounter3(actor);
    u8 number = operand(actor);

    return go_on_if(counter >= number, actor);
}

/*
 * @routine C1:1884 ActorScriptIfFourthCounterAtLeast
 * WHAT IT DOES: Script command $19. Goes on if the fourth counter is at least the number in
 * the script, else jumps.
 * HOW: The whole byte of the script is compared, so a number above 15 is never reached.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptIfFourthCounterAtLeast(u16 actor)
{
    u8 counter = ActorScriptCounter4(actor);
    u8 number = operand(actor);

    return go_on_if(counter >= number, actor);
}
