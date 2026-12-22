/* The doors at the head of the bank, through which the rest of the game reaches the big enemies' code. */
#include "som.h"

/*
 * @routine C2:0000 ActorDoorBigSetup
 * WHAT IT DOES: Door to the setting up of a map's big enemies.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: x, a leftover handed on to the setup script. Exit: the registers as the setup leaves them.
 */
struct r_a16_x16_y16 ActorDoorBigSetup(u8 x)
{
    return ActorSetupBigEnemies(x);
}

/*
 * @routine C2:0003 ActorDoorRunAll
 * WHAT IT DOES: Door to one frame's work of all actors of this bank.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the actors' routines do.
 * Entry: y, a leftover. Exit: the registers as they are left; of the first only the high byte counts.
 */
struct r_a16_x8_y8 ActorDoorRunAll(u16 y)
{
    return ActorRunFrame(y);
}

/*
 * @routine C2:0006 ActorDoorShowOne
 * WHAT IT DOES: Door to the drawing of one actor.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: record, the actor's record counted from $E000. Exit: what the drawing hands back.
 */
u8 ActorDoorShowOne(u16 record)
{
    return ActorShowOneFar(record);
}

/*
 * @routine C2:0009 ActorDoorBlank
 * WHAT IT DOES: Door to what the actors have to send to the screen in the vertical blank.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no; it must be called in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void ActorDoorBlank(void)
{
    ActorBlankTransfers();
}

/*
 * @routine C2:000C ActorDoorStepBetween
 * WHAT IT DOES: Door to the moving and drawing of the actors that take turns, each every second time.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: a leftover of the drawing.
 */
u8 ActorDoorStepBetween(void)
{
    return ActorStepBetweenFar();
}

/*
 * @routine C2:000F ActorDoorReset
 * WHAT IT DOES: Door to the first setting up of this bank's variables.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: seed, what the random numbers start from. Exit: nothing.
 */
void ActorDoorReset(u16 seed)
{
    ActorResetAll(seed);
}

/*
 * @routine C2:0012 ActorDoorBigReload
 * WHAT IT DOES: Door to the bringing back of a big enemy's pictures and colours.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the setup script does.
 * Entry: nothing. Exit: nothing.
 */
void ActorDoorBigReload(void)
{
    ActorReloadBigEnemy();
}

/*
 * @routine C2:0015 ActorDoorBarHeroes
 * WHAT IT DOES: Door to the routine that keeps the characters from walking into the first three actors.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorDoorBarHeroes(void)
{
    ActorBarHeroes();
}

/*
 * @routine C2:0018 ActorDoorMarkGone
 * WHAT IT DOES: Door to the marking of big enemies whose record says $40.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: leftovers; of the first only the high byte counts.
 */
struct r_a16_y8 ActorDoorMarkGone(void)
{
    return ActorMarkGone();
}
