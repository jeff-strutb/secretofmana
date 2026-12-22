/* Actor scripts: turning into another actor, sounds, chests, and picking targets by number. */
#include "som.h"

/* What the actor is to do, for the routine that carries it out. */
enum { ORDER_CHANGE_KIND = 0x43, ORDER_CHANGE_SPRITE = 0x81, ORDER_82 = 0x82, ORDER_SOUND = 0xC0 };

/* Gives the actor an order with the two bytes that follow the script's command. */
static void order_with_two(u16 actor, u8 order)
{
    u16 at;

    wr8(actor_order + actor, order);
    at = rd16(actor_script_pos + actor);
    wr8(actor_order_way + actor, rd8(actor_script_byte_1 + at));
    wr8(actor_order_pose + actor, rd8(actor_script_byte_2 + at));
}

/*
 * @routine C1:1F37 ActorScriptChangeKind
 * WHAT IT DOES: Script command $ED. Turns the actor into one of another kind.
 * HOW: Gives order $43 with the kind from the script; whoever carries out the order loads the
 * new kind and starts it.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the script rests after the command's two bytes.
 */
u16 ActorScriptChangeKind(u16 actor)
{
    u16 at;

    wr8(actor_order + actor, ORDER_CHANGE_KIND);
    at = rd16(actor_script_pos + actor);
    wr8(actor_order_way + actor, rd8(actor_script_byte_1 + at));
    return ActorScriptAdvanceStop(2, actor);
}

/*
 * @routine C1:1F4B ActorScriptChangeSprite
 * WHAT IT DOES: Script command $EF. Gives order $81, which puts the actor on the screen as
 * another kind, with two numbers from the script.
 * HOW: The second number becomes the actor's kind when the order is carried out.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the script rests after the command's three bytes.
 */
u16 ActorScriptChangeSprite(u16 actor)
{
    order_with_two(actor, ORDER_CHANGE_SPRITE);
    return ActorScriptAdvanceStop(3, actor);
}

/*
 * @routine C1:1F66 ActorScriptSound
 * WHAT IT DOES: Script command $EB. Sends the sound program an order and a number from the
 * script, heard from the side where the actor stands.
 * HOW: The side is the low byte of the actor's place across, brought down to sixteen steps by
 * halving, rounding and shifting; 1 is the least and 15 the most.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the script rests after the command's three bytes.
 */
u16 ActorScriptSound(u16 actor)
{
    u8 side;

    order_with_two(actor, ORDER_SOUND);
    side = rd8(actor_x + actor);
    side = LO(((side >> 1) + 4) >> 3);
    if (side == 0) {
        side = 1;
    }
    if (side >= 0x10) {
        side = 0x0F;
    }
    wr8(actor_order_length + actor, side);
    return ActorScriptAdvanceStop(3, actor);
}

/*
 * @routine C1:1F98 ActorScriptOrder82
 * WHAT IT DOES: Script command $F7. Gives order $82 with two numbers from the script.
 * HOW: Only stores the order and its numbers.
 * WAITS: no.
 * Entry: the actor's record. Exit: 0, the script rests after the command's three bytes.
 */
u16 ActorScriptOrder82(u16 actor)
{
    order_with_two(actor, ORDER_82);
    return ActorScriptAdvanceStop(3, actor);
}

/*
 * @routine C1:1FB3 ActorScriptCallChest
 * WHAT IT DOES: Calls the rule for the trap or the orb of an opened chest.
 * HOW: A far call with the data bank at work RAM.
 * WAITS: no.
 * Entry: the record of who opened it, the chest's record. Exit: nothing.
 */
void ActorScriptCallChest(u16 opener, u16 chest)
{
    StatusDoorPairRelease(opener, chest);
}

/*
 * @routine C1:1FC8 ActorScriptChestSpring
 * WHAT IT DOES: Script command $61. The chest springs its trap or gives its orb to its first
 * target.
 * HOW: Looks the target up and calls the chest's rule. Whether there is a target on the
 * screen is found out on the way, and not looked at.
 * WAITS: no.
 * Entry: a value handed on when there is no target; the chest's record. Exit: $FFFF, the
 * script goes on with its next command.
 */
u16 ActorScriptChestSpring(u16 given, u16 chest)
{
    struct r_x16_z target = ActorTargetFirst(given, chest);

    ActorScriptCallChest(target.x, chest);
    return ActorScriptAdvance1(chest);
}

/*
 * @routine C1:1FD1 ActorScriptNameFirstTarget
 * WHAT IT DOES: Script command $F0. Makes the actor with the number in the script the first
 * target.
 * HOW: Stores the number.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptNameFirstTarget(u16 actor)
{
    u16 at = rd16(actor_script_pos + actor);

    wr8(actor_first_target + actor, rd8(actor_script_byte_1 + at));
    return ActorScriptAdvance2(actor);
}

/*
 * @routine C1:1FDE ActorScriptNameSecondTarget
 * WHAT IT DOES: Script command $F1. Makes the actor with the number in the script the second
 * target.
 * HOW: Stores the number.
 * WAITS: no.
 * Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
 */
u16 ActorScriptNameSecondTarget(u16 actor)
{
    u16 at = rd16(actor_script_pos + actor);

    wr8(actor_second_target + actor, rd8(actor_script_byte_1 + at));
    return ActorScriptAdvance2(actor);
}
