/* The events' share of a frame: reading orders or writing text. */
#include "som.h"

/*
 * @routine C2:C786 EventTextStep
 * WHAT IT DOES: One frame of whatever the running event does: its next text, or the text being written.
 * HOW: While the text reader works for the event ($48) it gets its turn, and when bit 0 of $1D04 is clear
 * afterwards the text is over and $48 goes to 0. Otherwise, when no event runs ($D0), the bank 0 routine
 * for a frame without an event is called. Two places are read and not used: the led hero's record at $D4
 * and the number of the door at $010E, whose test leads to the same place either way.
 * WAITS: as the text reader does.
 * Entry: y handed through. Exit: y as the called routine leaves it.
 */
u8 EventTextStep(u8 y)
{
    if (rd8(event_text_runs) == 0) {
        if (rd8(event_state) == 0) {
            y = StatusDoorMessageFrame(y);
        }
        return y;
    }

    (void)rd16(led_hero);
    y = TextDoorTalkFrame(y);
    (void)rd16(door_number);
    if (!(rd8(text_status) & 1)) {
        wr8(event_text_runs, 0);
    }
    return y;
}
