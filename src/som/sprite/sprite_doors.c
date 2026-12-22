/* The far doors at the head of the bank, for callers in the other banks. */
#include "som.h"

/*
 * @routine C1:0010 SpriteDoorRestartFirst
 * WHAT IT DOES: Door to the first of two restarts, which begin the program afresh.
 * HOW: A jump. The restart resets the stack, does its setting up and goes on in bank E0;
 * it does not come back here.
 * WAITS: no.
 * Entry: nothing. Exit: does not return in the original.
 */
void SpriteDoorRestartFirst(void)
{
    BootTitleFirst();
}

/*
 * @routine C1:0014 SpriteDoorBlockCopy
 * WHAT IT DOES: Door to the block copy that is steered by a small record.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: what the copy takes: a word, the record's offset and an offset beside it. Exit: nothing.
 */
void SpriteDoorBlockCopy(u16 word, u16 record, u16 offset)
{
    BootUnpack(word, record, offset);
}

/*
 * @routine C1:0018 SpriteDoorRestartSecond
 * WHAT IT DOES: Door to the second of two restarts, which begin the program afresh.
 * HOW: A jump. It differs from the first restart in the place in bank E0 where it goes on.
 * WAITS: no.
 * Entry: nothing. Exit: does not return in the original.
 */
void SpriteDoorRestartSecond(void)
{
    BootTitleSecond();
}

/*
 * @routine C1:0020 ActorDoorScriptStart
 * WHAT IT DOES: Door to the routine that starts an actor's script by the actor's kind.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: the kind, the actor's record. Exit: what the routine hands back.
 */
struct r_a16_y16 ActorDoorScriptStart(u16 kind, u16 actor)
{
    return ActorScriptStart(kind, actor);
}

/*
 * @routine C1:0024 ActorDoorScriptInterrupt
 * WHAT IT DOES: Door to the routine that makes an actor run a numbered script now and go on
 * with its own afterwards.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: the script's number, the actor's record. Exit: what the routine hands back.
 */
struct r_a16_y16 ActorDoorScriptInterrupt(u16 script, u16 actor)
{
    return ActorScriptInterrupt(script, actor);
}

/*
 * @routine C1:0028 ActorDoorScriptRun
 * WHAT IT DOES: Door to the routine that runs an actor's script up to its next action.
 * HOW: A near call and a far return. The overflow flag goes along because one script order
 * looks at it by mistake.
 * WAITS: no.
 * Entry: the actor's record, the overflow flag. Exit: the actor's record in bank 7E.
 */
u16 ActorDoorScriptRun(u16 actor, bool overflow)
{
    return ActorScriptRun(actor, overflow);
}

/*
 * @routine C1:0030 EffectDoorSetUp
 * WHAT IT DOES: Door to the routine that sets up the effect kept at $7E:8436.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectDoorSetUp(void)
{
    EffectWanderersOpen();
}

/*
 * @routine C1:0034 EffectDoorUpdate
 * WHAT IT DOES: Door to the routine that brings the effect kept at $7E:8436 up to date.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectDoorUpdate(void)
{
    EffectWanderersUpdate();
}

/*
 * @routine C1:0038 SpriteDoorRunParts
 * WHAT IT DOES: Door to the routine that goes through the sprite parts of one actor.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: the actor's record, of which the high byte counts. Exit: nothing.
 */
void SpriteDoorRunParts(u16 actor)
{
    EffectRun(actor);
}

/*
 * @routine C1:0040 SpriteWaitPadTwoR
 * WHAT IT DOES: Stops everything until R is held on the second controller; nothing calls it.
 * HOW: The byte at $0100 is $40 meanwhile and is put back afterwards. Each round lets an
 * interrupt pass, counts a 16-bit register once round and reads the controller.
 * WAITS: for an interrupt each round, and for R on the second controller.
 * Entry: nothing. Exit: nothing.
 */
void SpriteWaitPadTwoR(void)
{
    enum { MEANWHILE = 0x40, BUTTON_R = 0x10 };
    u8 before = rd8(vertical_blank_jump);
    u8 buttons;

    wr8(vertical_blank_jump, MEANWHILE);
    do {
        wait_for_interrupt();
        for (u32 delay = 0x10000; delay != 0; delay--) {
        }
        (void)rd8(JOY2H);
        buttons = rd8(JOY2L);
    } while (!(buttons & BUTTON_R));
    wr8(vertical_blank_jump, before);
}
