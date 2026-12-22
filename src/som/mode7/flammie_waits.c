/* Waiting for the picture in the show of Flammie's coming, which runs without interrupts. */
#include "som.h"

enum { IN_BLANK = 0x80 };

/*
 * @routine C6:459C FlightFlammieWaitFrame
 * WHAT IT DOES: Waits for the start of the next vertical blank.
 * HOW: If a blank is on, lets it pass first.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieWaitFrame(void)
{
    while ((rd8(HVBJOY) & IN_BLANK) != 0) { }
    while ((rd8(HVBJOY) & IN_BLANK) == 0) { }
}

/*
 * @routine C6:45A9 FlightFlammieWaitColors
 * WHAT IT DOES: Waits for the start of the next vertical blank, before the colors are sent.
 * HOW: The same as the routine at C6:459C.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieWaitColors(void)
{
    while ((rd8(HVBJOY) & IN_BLANK) != 0) { }
    while ((rd8(HVBJOY) & IN_BLANK) == 0) { }
}
