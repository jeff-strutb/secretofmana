/* How a thread of the title program waits: for a message, for its timer, or only for the others' turn. */
#include "som.h"

/* A thread's record. */
#define THREAD_STATE  (title_record_head + 2)
#define THREAD_INBOX  (title_record_head + 10) /* its first message, 0 for none, POKED to be woken without one */
#define THREAD_TIMER  (title_record_head + 12)
enum { POKED = 0xFFFF };

/* A message. */
#define MESSAGE_SENDER (title_record_head + 2)
#define MESSAGE_VALUE  (title_record_head + 4)
enum { SENDER_PADS = 0xFE, SENDER_TIMER = 0xFF };
enum { PADS_BUTTON = 1 };

/* The adapter for more controllers on the first port, as TitlePadAdapters tells of it. */
enum { ADAPTER_PORT_1 = 0x40 };
enum { REG_FULL_BRIGHT = 0x0F, BLINK_FRAMES = 48 };
enum { SOUND_PAUSE = 0xF6, SOUND_GO_ON = 0xF7 };

/* The running thread's timer. */
static u16 own_timer(void)
{
    u16 thread = rd16(title_thread_running);

    return rd16(THREAD_TIMER + thread);
}

/*
 * @routine E0:ABAD TitleThreadWaitMessage
 * WHAT IT DOES: Puts the running thread to sleep until a message comes or what its timer had left is over.
 * HOW: Lets the timer go on, gives way to the other threads and stops the timer when it is back. The message
 * of a timer is given back to the pool at once.
 * WAITS: for a message or the timer.
 * Entry: nothing. Exit: A, of which only the high byte means anything, and the message's address in bank 7F,
 * or 0 if it was the timer's or none.
 */
struct r_a16_x16 TitleThreadWaitMessage(void)
{
    struct r_a16_x16_drop woken;
    struct r_a16_x16 got;
    u8 sender;

    TitleTimerResume(own_timer());
    woken = TitleThreadSwitch();
    TitleTimerStop(own_timer());
    got.a = woken.a;
    got.x = woken.x;
    if (got.x == 0) {
        TitleThreadWaitTail();
        return got;
    }
    sender = rd8(MESSAGE_SENDER + got.x);
    got.a = W(HI(got.a), sender);
    if (sender == SENDER_TIMER) {
        got.a = TitleMessageGive(got.a, got.x);
        got.x = 0;
    }
    return got;
}

/*
 * @routine E0:ABE7 TitleThreadWait
 * WHAT IT DOES: Puts the running thread to sleep for a number of frames, or until a message comes.
 * HOW: Sets its timer and gives way to the others. With 0 frames it does not sleep: it marks itself as
 * woken, so that it only lets the others have their turn. Back again it stops the timer. The message of its
 * own timer is given back to the pool; one of another timer is handed on like any other.
 * WAITS: for the frames or a message.
 * Entry: the frames, or 0. Exit: A, of which only the high byte means anything, and the message's address in
 * bank 7F, or 0 if the time is up or there was none.
 */
struct r_a16_x16 TitleThreadWait(u16 frames)
{
    struct r_a16_x16_drop woken;
    struct r_a16_x16 got;

    if (frames == 0) {
        u16 thread = rd16(title_thread_running);

        if (rd16(THREAD_INBOX + thread) == 0) {
            wr16(THREAD_INBOX + thread, POKED);
        }
    } else {
        TitleTimerSet(own_timer(), frames);
    }
    woken = TitleThreadSwitch();
    TitleTimerStop(own_timer());
    got.a = woken.a;
    got.x = woken.x;
    if (got.x != 0) {
        got.a = LO(rd16(MESSAGE_SENDER + got.x));
        if (got.a == SENDER_TIMER) {
            got.a = own_timer();
            if (got.a == rd16(MESSAGE_VALUE + got.x)) {
                got.a = TitleMessageGive(got.a, got.x);
                got.x = 0;
            }
        }
    }
    TitleThreadWaitTail();
    return got;
}

/*
 * @routine E0:AC3F TitleThreadWaitTail
 * WHAT IT DOES: The common end of the two waits.
 * HOW: The original pulls back the registers that both have pushed; the C has nothing to do.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleThreadWaitTail(void)
{
}

/*
 * @routine E0:AC44 TitleThreadGiveWay
 * WHAT IT DOES: Lets the other threads run without putting the running one to sleep. The interrupt does this
 * once a frame.
 * HOW: Without a message the thread is marked as woken, so it stays among the ready.
 * WAITS: for the thread's next turn.
 * Entry: nothing. Exit: A, of which only the high byte means anything, and a message that was there, or 0.
 */
struct r_a16_x16 TitleThreadGiveWay(void)
{
    u16 thread = rd16(title_thread_running);
    struct r_a16_x16_drop woken;
    struct r_a16_x16 got;

    if (rd16(THREAD_INBOX + thread) == 0) {
        wr16(THREAD_INBOX + thread, POKED);
    }
    woken = TitleThreadSwitch();
    got.a = woken.a;
    got.x = woken.x;
    return got;
}

/*
 * @routine E0:AE37 TitleAdapterPause
 * WHAT IT DOES: Holds the intro as long as an adapter for more controllers is found on the first port, and
 * blinks the line about the error.
 * HOW: Only when the program's copy of the brightness register is at full. The sound is paused; a timer of
 * its own changes between the line and a blank one every 48 frames. All other messages are sent once more to
 * the thread itself, so none is lost; news of the pads are dropped. At the end the line is blanked, the timer
 * given back and the sound goes on.
 * WAITS: for the adapter to be taken off.
 * Entry: X, not used. Exit: nothing.
 */
void TitleAdapterPause(u16 x)
{
    u16 timer;
    u8 shown = 0xFF;

    (void)x;
    if ((TitlePadAdapters() & ADAPTER_PORT_1) == 0 || rd8(title_record_head + TitleRegisterValues()) != REG_FULL_BRIGHT) {
        return;
    }
    wr8(sound_order, SOUND_PAUSE);
    SoundOrderDoor();
    timer = TitleTimerTake(TitleThreadSelf().a);

    TitleIntroAdapterLine(shown);
    TitleTimerSet(timer, BLINK_FRAMES);
    while ((TitlePadAdapters() & ADAPTER_PORT_1) != 0) {
        struct r_a16_x16 message = TitleMessageWait();
        u8 sender = rd8(MESSAGE_SENDER + message.x);

        if (sender == SENDER_TIMER) {
            (void)TitleMessageGive(W(HI(message.a), sender), message.x);
            shown ^= 0xFF;
            TitleIntroAdapterLine(shown);
            TitleTimerSet(timer, BLINK_FRAMES);
        } else if (sender == SENDER_PADS) {
            (void)TitleMessageGive(W(HI(message.a), sender), message.x);
        } else {
            u8 self = TitleThreadSelf().a;

            (void)TitleMessageSend(W(HI(message.a), self), message.x);
        }
    }

    if (shown != 0) {
        TitleIntroAdapterLine(shown ^ 0xFF);
    }
    TitleTimerGive(timer);
    wr8(sound_order, SOUND_GO_ON);
    SoundOrderDoor();
}

/*
 * @routine E0:AEC4 TitleWaitOrButton
 * WHAT IT DOES: Waits like TitleThreadWait, but sorts out the messages of the pads.
 * HOW: First TitleAdapterPause. With 0 frames it goes on with what the timer had left. Of the pads' messages
 * only the one with the value 1 ends the wait; the others are thrown away and the wait goes on with the time
 * that is left.
 * WAITS: for the frames, a message or a button, and for an adapter to be taken off.
 * Entry: the frames, or 0. Exit: X the message and A's low byte its sender less $FE; or X 0 and A's low byte
 * 1 if the time is up, 0 for the pads' message.
 */
struct r_a16_x16 TitleWaitOrButton(u16 frames)
{
    for (;;) {
        struct r_a16_x16 got;
        u8 kind, value;

        TitleAdapterPause(frames);
        got = frames != 0 ? TitleThreadWait(frames) : TitleThreadWaitMessage();
        if (got.x == 0) {
            got.a = W(HI(got.a), 1);
            return got;
        }
        kind = (u8)(rd8(MESSAGE_SENDER + got.x) - SENDER_PADS);
        if (kind != 0) {
            got.a = W(HI(got.a), kind);
            return got;
        }
        value = rd8(MESSAGE_VALUE + got.x);
        got.a = TitleMessageGive(W(HI(got.a), value), got.x);
        got.x = 0;
        if (value == PADS_BUTTON) {
            got.a = W(HI(got.a), 0);
            return got;
        }
        frames = 0;
    }
}
