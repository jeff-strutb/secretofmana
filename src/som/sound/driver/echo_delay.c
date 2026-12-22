/*
 * echo_delay.c: changing the echo buffer's size without old sound coming
 * back out of it.
 *
 * The buffer ends at $FA00 and takes 2 KB for each 16 ms of delay.
 */
#include "driver.h"

enum {
    ECHO_END_PAGE = 0xFA, PAGES_A_DELAY = 8,
    ECHO_WRITES_OFF = 0x20,                     /* in DSP_FLAGS */
    TIMER1_PERIOD = 0x80,                       /* 16 ms in 125 us */
    FILTERS = 4, FILTER_TAPS = 8
};

/*
 * @routine SPC:12DE BeginEchoDelay
 * WHAT IT DOES: Turns the echo off and gives the DSP a buffer of a new size.
 * HOW: Echo writes are switched off first; then the echo switches, feedback and volume
 * go to 0. The delay before is read back from the DSP, for FinishEchoDelay to wait it
 * out. A delay of 0 gets the room of 1. Timer 1 starts at 16 ms a tick.
 * WAITS: no.
 * Entry: zEchoDelay. Exit: X kept; zEchoDelayOld, zEchoPointer the buffer's start.
 */
void BeginEchoDelay(void)
{
    u8 delay, page;

    wr8(DSP_ADDRESS, DSP_FLAGS);
    wr8(DSP_DATA, rd8(DSP_DATA) | ECHO_WRITES_OFF);
    WriteDsp(DSP_ECHO_ON, 0);
    WriteDsp(DSP_ECHO_FEEDBACK, 0);
    WriteDsp(DSP_ECHO_LEFT, 0);
    WriteDsp(DSP_ECHO_RIGHT, 0);
    wr8(DSP_ADDRESS, DSP_ECHO_DELAY);
    wr8(zEchoDelayOld, rd8(DSP_DATA) & 0x0F);
    delay = rd8(zEchoDelay);
    WriteDsp(DSP_ECHO_DELAY, delay);
    if (delay == 0)
        delay = 1;
    page = (u8)(ECHO_END_PAGE - PAGES_A_DELAY * delay);
    WriteDsp(DSP_ECHO_PAGE, page);
    wr8(zEchoPointer + 1, page);
    wr8(zEchoPointer, 0);
    wr8(CONTROL, TIMER0_ON);
    wr8(TIMER1, TIMER1_PERIOD);
    wr8(CONTROL, TIMER0_ON | TIMER1_ON);
    (void)rd8(COUNTER1);
}

/* Waits until timer 1 has ticked as often as a delay is long. */
static void wait_delay(u16 delay)
{
    u8 ticks = rd8(COUNTER1);

    while (ticks < rd8(delay)) {
        while (rd8(COUNTER1) == 0)
            ;
        ticks++;
    }
}

/*
 * @routine SPC:132F FinishEchoDelay
 * WHAT IT DOES: Clears the new echo buffer and turns the echo on, with the song's
 * volume, filter and feedback.
 * HOW: The DSP goes on in the old buffer's length until it has come round, so the old
 * delay has to pass before echo writes are switched on; then the new one, until the
 * buffer holds nothing but what was written since. Volume, filter and feedback follow.
 * WAITS: for timer 1: the old delay, less what the clearing took, and the new one.
 * Entry: as BeginEchoDelay leaves it; zEchoVolume, zEchoFilter, zEchoFeedback. Exit:
 * nothing kept.
 */
void FinishEchoDelay(void)
{
    u8 at = 0;
    u8 volume, filter, reg;

    do {
        do
            wr8((u16)(rd16(zEchoPointer) + at), 0);
        while (++at != 0);
        (void)increase(zEchoPointer + 1);
    } while (rd8(zEchoPointer + 1) != ECHO_END_PAGE);
    wait_delay(zEchoDelayOld);
    wr8(DSP_ADDRESS, DSP_FLAGS);
    wr8(DSP_DATA, rd8(DSP_DATA) & (u8)~ECHO_WRITES_OFF);
    wait_delay(zEchoDelay);

    volume = rd8(zEchoVolume);
    WriteDsp(DSP_ECHO_LEFT, volume);
    WriteDsp(DSP_ECHO_RIGHT, volume);
    (void)keep_bits(zEchoFilter, FILTERS - 1);
    filter = (u8)(rd8(zEchoFilter) * FILTER_TAPS);
    for (reg = DSP_ECHO_FILTER; reg < 0x80; reg += 0x10) {
        u8 tap = rd8(EchoFilters + filter++);

        WriteDsp(reg, tap);
    }
    WriteDsp(DSP_ECHO_FEEDBACK, rd8(zEchoFeedback));
}
