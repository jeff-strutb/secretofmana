/* Going into the game: from the title, from the menus, and with nothing on the screen. */
#include "som.h"

/*
 * @routine C0:8000 MenuReadPadsDoor
 * WHAT IT DOES: Reads the pads for the menus, which run from other banks.
 * HOW: A far door to the routine that reads them.
 * WAITS: as reading the pads does.
 * Entry: y only handed on. Exit: a and y as from reading the pads.
 */
struct r_a16_y16 MenuReadPadsDoor(u8 y)
{
    struct r_a16_y8 pads = ScreenReadPadsFar(y);
    return (struct r_a16_y16){ pads.a, pads.y };
}

/*
 * @routine C0:8004 BootRestartFar
 * WHAT IT DOES: Starts the game again from the beginning.
 * HOW: A door for code in other banks: makes sure of the native mode and 8-bit
 * registers and goes to the program's start.
 * WAITS: no.
 * Entry: nothing. Exit: does not return.
 */
void BootRestartFar(void)
{
    SpriteDoorRestartFirst();
}

/*
 * @routine C0:800C BootEnterGame
 * WHAT IT DOES: Begins to play, in a new game or a loaded one, on a given map.
 * HOW: The stack starts afresh and the screen registers and the engine's places on the
 * direct page are cleared. The map is entered by the event code $0800 plus
 * its number; $A0 at $E0 is the way the heroes come in.
 * WAITS: as the main loop of the map does.
 * Entry: a the number of the way into the map. Exit: does not return.
 */
void BootEnterGame(u16 a)
{
    stack_switch(0x01FF);
    ScreenResetRegisters();
    FlightFirstValues();
    (void)EventStartFar(a | 0x0800, 0, false);
    wr8(leave_state, 0);
    wr8(leave_way_and_facing, 0xA0);
    MapRun();
}

/*
 * @routine C0:87C4 ScreenSwitchOff
 * WHAT IT DOES: Makes the screen dark and stops interrupts, line effects and windows.
 * HOW: Only the reading of the pads stays on. The window for the sprites is
 * switched off twice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenSwitchOff(void)
{
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0x01);
    wr8(HDMAEN, 0);
    wr8(W12SEL, 0);
    wr8(W34SEL, 0);
    wr8(WOBJSEL, 0);
    wr8(WOBJSEL, 0);
}

/* Bits of the led hero's $E02C: which player leads him. */
enum {
    PLAYER_TWO = 0x02,
    PLAYER_THREE = 0x04
};

/*
 * @routine C0:87E0 FlightReadPads
 * WHAT IT DOES: Reads the pads while flying, and lets the player who leads the party
 * steer, whichever pad he has.
 * HOW: The new presses of the three pads are at $CC, $CD and $CE. Those of the
 * leading player are kept at $CC and are put back to his own place before
 * the pads are read, so that nothing not yet taken is lost. Afterwards his
 * new presses and the buttons he holds go to the first player's places.
 * WAITS: as reading the pads does.
 * Entry: nothing. Exit: nothing.
 */
void FlightReadPads(void)
{
    u16 hero = rd16(led_hero);
    u8 player = rd8(object_player + hero);
    if (player & PLAYER_TWO) {
        wr8(pads_pressed + 1, rd8(pads_pressed));
    } else if (player & PLAYER_THREE) {
        wr8(pads_pressed + 2, rd8(pads_pressed));
    }

    (void)ScreenReadPads(0);

    hero = rd16(led_hero);
    player = rd8(object_player + hero);
    if (player & PLAYER_TWO) {
        wr8(pads_pressed, rd8(pads_pressed + 1));
        wr8(pads_held, rd8(pads_held + 2));
        wr8(pads_held + 1, rd8(pads_held + 3));
    } else if (player & PLAYER_THREE) {
        wr8(pads_pressed, rd8(pads_pressed + 2));
        wr8(pads_held, rd8(pads_held + 4));
        wr8(pads_held + 1, rd8(pads_held + 5));
    }
}
