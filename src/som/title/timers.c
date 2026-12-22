/* The title program's timers: each thread has one, counted down once a frame. */
#include "som.h"

/* A timer, four bytes, 32 of them from the address in title_timers. */
#define TIMER_STATE  title_record_head
#define TIMER_THREAD (title_record_head + 1)
#define TIMER_LEFT   (title_record_head + 2) /* frames to go, a word */
#define TIMER_LEFT_HIGH (title_record_head + 3)
enum { TIMERS = 32, TIMER_BYTES = 4 };
enum { TIMER_FREE = 0, TIMER_STOPPED = 1, TIMER_RUNS = 2 };

/* A message between threads. */
#define MESSAGE_SENDER (title_record_head + 2)
#define MESSAGE_VALUE  (title_record_head + 4)
enum { SENDER_TIMER = 0xFF };

/*
 * @routine E0:CB57 TitleTimerInit
 * WHAT IT DOES: Makes the table of the 32 timers, all free.
 * HOW: Takes 128 bytes filled with 0 and keeps their address.
 * WAITS: no.
 * Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
 */
void TitleTimerInit(u16 a)
{
    u16 table = TitleMemoryTakeFilled(W(HI(a), 0), TIMERS * TIMER_BYTES);

    wr16(title_timers, table);
}

/*
 * @routine E0:CB71 TitleTimerFreeTable
 * WHAT IT DOES: Gives back the memory of the timers.
 * HOW: Hands the table's address to the memory routine. Nothing in the program calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleTimerFreeTable(void)
{
    TitleMemoryGive(rd16(title_timers));
}

/*
 * @routine E0:CB86 TitleTimerTake
 * WHAT IT DOES: Takes a free timer for a thread.
 * HOW: The first one whose state is 0, with interrupts off. It gets the thread's number and is stopped.
 * WAITS: no.
 * Entry: the thread's number in the low byte. Exit: the timer's address in bank 7F, or 0 if none is free.
 */
u16 TitleTimerTake(u16 a)
{
    u8 thread = LO(a);
    u16 timer = rd16(title_timers);
    int i;

    for (i = 0; i < TIMERS; i++) {
        if (rd8(TIMER_STATE + timer) == TIMER_FREE) {
            wr8(TIMER_THREAD + timer, thread);
            wr8(TIMER_STATE + timer, TIMER_STOPPED);
            return timer;
        }
        timer = (u16)(timer + TIMER_BYTES);
    }
    return 0;
}

/*
 * @routine E0:CBCA TitleTimerGive
 * WHAT IT DOES: Gives a timer back.
 * HOW: Its state becomes 0.
 * WAITS: no.
 * Entry: the timer's address in bank 7F. Exit: nothing.
 */
void TitleTimerGive(u16 timer)
{
    wr8(TIMER_STATE + timer, TIMER_FREE);
}

/*
 * @routine E0:CBDC TitleTimerGiveThread
 * WHAT IT DOES: Gives back all timers of a thread that has ended.
 * HOW: Goes through all 32, with interrupts off.
 * WAITS: no.
 * Entry: the thread's number in the low byte. Exit: nothing.
 */
void TitleTimerGiveThread(u16 a)
{
    u8 thread = LO(a);
    u16 timer = rd16(title_timers);
    int i;

    for (i = 0; i < TIMERS; i++) {
        if (thread == rd8(TIMER_THREAD + timer)) {
            wr8(TIMER_STATE + timer, TIMER_FREE);
        }
        timer = (u16)(timer + TIMER_BYTES);
    }
}

/*
 * @routine E0:CC16 TitleTimerSet
 * WHAT IT DOES: Sets a timer to a number of frames and starts it.
 * HOW: With 0 frames it is started and stopped again at once.
 * WAITS: no.
 * Entry: the timer's address in bank 7F, the frames. Exit: nothing.
 */
void TitleTimerSet(u16 timer, u16 frames)
{
    wr16(TIMER_LEFT + timer, frames);
    wr8(TIMER_STATE + timer, TIMER_RUNS);
    if (frames == 0) {
        wr8(TIMER_STATE + timer, TIMER_STOPPED);
    }
}

/*
 * @routine E0:CC43 TitleTimerStop
 * WHAT IT DOES: Stops a timer; the frames it has to go stay.
 * HOW: Its state becomes 1.
 * WAITS: no.
 * Entry: the timer's address in bank 7F. Exit: nothing.
 */
void TitleTimerStop(u16 timer)
{
    wr8(TIMER_STATE + timer, TIMER_STOPPED);
}

/*
 * @routine E0:CC57 TitleTimerResume
 * WHAT IT DOES: Lets a stopped timer go on.
 * HOW: Starts it, and stops it again if it has no frames to go.
 * WAITS: no.
 * Entry: the timer's address in bank 7F. Exit: nothing.
 */
void TitleTimerResume(u16 timer)
{
    u8 low, high;

    wr8(TIMER_STATE + timer, TIMER_RUNS);
    low = rd8(TIMER_LEFT + timer);
    high = rd8(TIMER_LEFT_HIGH + timer);
    if ((low | high) == 0) {
        wr8(TIMER_STATE + timer, TIMER_STOPPED);
    }
}

/*
 * @routine E0:CC78 TitleTimerStopAgain
 * WHAT IT DOES: Stops a timer: the same routine as TitleTimerStop once more.
 * HOW: Its state becomes 1. Nothing in the program calls it.
 * WAITS: no.
 * Entry: the timer's address in bank 7F. Exit: nothing.
 */
void TitleTimerStopAgain(u16 timer)
{
    wr8(TIMER_STATE + timer, TIMER_STOPPED);
}

/*
 * @routine E0:CC8C TitleTimerRunOut
 * WHAT IT DOES: Tells a thread that its timer has run out.
 * HOW: Sends it a message with sender $FF and the timer's address as its value, then stops the timer.
 * WAITS: no.
 * Entry: the timer's address in bank 7F. Exit: the same address.
 */
u16 TitleTimerRunOut(u16 timer)
{
    u16 message = TitleMessageTake(timer).x;
    u8 thread;

    wr16(MESSAGE_VALUE + message, timer);
    wr8(MESSAGE_SENDER + message, SENDER_TIMER);
    thread = rd8(TIMER_THREAD + timer);
    (void)TitleMessageSend(W(HI(timer), thread), message);
    wr8(TIMER_STATE + timer, TIMER_STOPPED);
    return timer;
}

/*
 * @routine E0:CCB7 TitleTimerCountEarly
 * WHAT IT DOES: Counts timers down in what is left of the picture before the vertical blank.
 * HOW: Before each timer it latches the beam's line and leaves off from line $DE on. Only the line's low byte
 * is looked at. How many timers it did not get to is kept for TitleTimerCountRest.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleTimerCountEarly(void)
{
    enum { LAST_LINES = 0xDE };
    u16 timer = rd16(title_timers);
    u8 left = TIMERS;

    do {
        u8 line;

        (void)rd8(SLHV);
        line = rd8(OPVCT);
        (void)rd8(OPVCT);
        if (line >= LAST_LINES) {
            break;
        }
        if (rd8(TIMER_STATE + timer) == TIMER_RUNS && dec16(TIMER_LEFT + timer) == 0) {
            timer = TitleTimerRunOut(timer);
        }
        timer = (u16)(timer + TIMER_BYTES);
        left--;
    } while (left != 0);
    wr8(title_timers_left, left);
}

/*
 * @routine E0:CD05 TitleTimerCountRest
 * WHAT IT DOES: Counts down the timers that TitleTimerCountEarly did not get to, after the vertical blank's
 * work.
 * HOW: Starts as many timers before the table's end as are left. The number is read as a word, though only
 * its low byte is ever written.
 * WAITS: no.
 * Entry: X, handed back if nothing is left to do. Exit: X, else the address after the last timer.
 */
u16 TitleTimerCountRest(u16 x)
{
    u16 left = rd16(title_timers_left);
    u16 timer;

    if (left == 0) {
        return x;
    }
    timer = (u16)((u16)((u16)(TIMERS - left) << 2) + rd16(title_timers));
    do {
        if ((rd16(TIMER_STATE + timer) & 0x00FF) == TIMER_RUNS && dec16(TIMER_LEFT + timer) == 0) {
            timer = TitleTimerRunOut(timer);
        }
        timer = (u16)(timer + TIMER_BYTES);
        left--;
    } while (left != 0);
    return timer;
}
