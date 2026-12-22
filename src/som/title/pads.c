/* The title program's controllers: five pads, their buttons, and the threads that want to hear of them. */
#include "som.h"

/* A pad's record, 16 bytes, five of them from the address in title_pads. */
#define PAD_CONNECTED     title_record_head
#define PAD_THREAD        (title_record_head + 1) /* the thread it belongs to, 0 for none */
#define PAD_HELD          (title_record_head + 2)
#define PAD_PRESSED       (title_record_head + 4) /* pressed since the last frame */
#define PAD_RELEASED      (title_record_head + 6) /* let go since the last frame */
#define PAD_WANT_PRESSED  (title_record_head + 8) /* the buttons whose pressing the thread wants to hear of */
#define PAD_WANT_RELEASED (title_record_head + 10)
enum { PADS = 5, PAD_RECORD = 16, PADS_ROOM = PADS * PAD_RECORD };

/* A message between threads. */
#define MESSAGE_SENDER (title_record_head + 2)
#define MESSAGE_KIND   (title_record_head + 4)
#define MESSAGE_PAD    (title_record_head + 5)
#define MESSAGE_VALUE  (title_record_head + 6)
enum { SENDER_PADS = 0xFE, KIND_PRESSED = 1, KIND_RELEASED = 2 };

enum { PADS_READ_BY_HARDWARE = 0x01 };

static u16 pad_record(u8 number)
{
    return (u16)(number * PAD_RECORD + rd16(title_pads));
}

/*
 * @routine E0:A2EB TitlePadInit
 * WHAT IT DOES: Gets the controllers ready.
 * HOW: Five records of 0, a first look for adapters, and the hardware set to read the pads each frame.
 * WAITS: no.
 * Entry: A, whose high byte goes on to the memory routine. Exit: A, of which only the high byte means
 * anything.
 */
u16 TitlePadInit(u16 a)
{
    u16 records = TitleMemoryTakeFilled(W(HI(a), 0), PADS_ROOM);
    u8 enabled;

    wr16(title_pads, records);
    a = TitlePadFindAdapters(records);
    enabled = rd8(title_nmitimen) | PADS_READ_BY_HARDWARE;
    wr8(title_nmitimen, enabled);
    wr8(NMITIMEN, enabled);
    return W(HI(a), enabled);
}

/*
 * @routine E0:A314 TitlePadFree
 * WHAT IT DOES: Gives the memory of the controllers back and stops their reading.
 * HOW: The reverse of TitlePadInit. Nothing in the program calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitlePadFree(void)
{
    u8 enabled;

    TitleMemoryGive(rd16(title_pads));
    enabled = (u8)(rd8(title_nmitimen) & ~PADS_READ_BY_HARDWARE);
    wr8(title_nmitimen, enabled);
    wr8(NMITIMEN, enabled);
}

/*
 * @routine E0:A335 TitlePadTakeOne
 * WHAT IT DOES: Gives a pad to the running thread.
 * HOW: Writes the thread's number in the pad's record. Nothing in the program calls it.
 * WAITS: no.
 * Entry: the pad's number in the low three bits. Exit: nothing.
 */
void TitlePadTakeOne(u8 number)
{
    u16 pad = pad_record(number & 0x07);

    wr8(PAD_THREAD + pad, TitleThreadSelf().a);
}

/*
 * @routine E0:A351 TitlePadTake
 * WHAT IT DOES: Gives a pad, or all five, to the running thread.
 * HOW: Writes the thread's number in the records.
 * WAITS: no.
 * Entry: the pad's number in the low byte, 5 or more for all; X is not used. Exit: A, of which only the
 * high byte means anything, that of the last address worked out.
 */
u16 TitlePadTake(u16 number, u16 x)
{
    u8 thread = TitleThreadSelf().a;
    u16 pad;
    int i;

    (void)x;
    if (LO(number) < PADS) {
        pad = pad_record(LO(number));
        wr8(PAD_THREAD + pad, thread);
        return pad;
    }
    pad = rd16(title_pads);
    for (i = 0; i < PADS; i++) {
        wr8(PAD_THREAD + pad, thread);
        pad = (u16)(pad + PAD_RECORD);
    }
    return pad;
}

/*
 * @routine E0:A3A5 TitlePadGive
 * WHAT IT DOES: Takes a pad from its thread, or from the running thread all it has.
 * HOW: Writes 0 as the thread's number. A single pad is not asked whose it is.
 * WAITS: no.
 * Entry: the pad's number in the low byte, 5 or more for all; X is not used. Exit: the last address worked
 * out, in A only its high byte means anything.
 */
struct r_a16_x16 TitlePadGive(u16 number, u16 x)
{
    u8 thread = TitleThreadSelf().a;
    u16 pad;
    int i;

    (void)x;
    if (LO(number) < PADS) {
        pad = pad_record(LO(number));
        wr8(PAD_THREAD + pad, 0);
        return (struct r_a16_x16){ pad, pad };
    }
    pad = rd16(title_pads);
    for (i = 0; i < PADS; i++) {
        if (thread == rd8(PAD_THREAD + pad)) {
            wr8(PAD_THREAD + pad, 0);
        }
        pad = (u16)(pad + PAD_RECORD);
    }
    return (struct r_a16_x16){ pad, pad };
}

/* Sets a word in one pad's record, or with number 5 or more in all of the running thread's. */
static void set_wanted(u32 wanted, u8 number, u16 buttons)
{
    u8 thread;
    u16 pad;
    int i;

    if (number < PADS) {
        wr16(wanted + pad_record(number), buttons);
        return;
    }
    thread = TitleThreadSelf().a;
    pad = rd16(title_pads);
    for (i = 0; i < PADS; i++) {
        if (LO(rd16(PAD_THREAD + pad)) == thread) {
            wr16(wanted + pad, buttons);
        }
        pad = (u16)(pad + PAD_RECORD);
    }
}

/*
 * @routine E0:A3FC TitlePadWantPressed
 * WHAT IT DOES: Says which buttons a pad's thread wants to hear of when they are pressed.
 * HOW: Writes them in the record of one pad, or of all that belong to the running thread.
 * WAITS: no.
 * Entry: the pad's number in the low byte, 5 or more for all; the buttons. Exit: nothing.
 */
void TitlePadWantPressed(u16 number, u16 buttons)
{
    set_wanted(PAD_WANT_PRESSED, LO(number), buttons);
}

/*
 * @routine E0:A45F TitlePadWantReleased
 * WHAT IT DOES: Says which buttons a pad's thread wants to hear of when they are let go.
 * HOW: As TitlePadWantPressed, with the other word of the record. Nothing in the program calls it.
 * WAITS: no.
 * Entry: the pad's number in the low byte, 5 or more for all; the buttons. Exit: nothing.
 */
void TitlePadWantReleased(u16 number, u16 buttons)
{
    set_wanted(PAD_WANT_RELEASED, LO(number), buttons);
}

/*
 * @routine E0:A4C2 TitlePadWatchAdapters
 * WHAT IT DOES: Has the running thread told when an adapter is put on a controller port or taken off.
 * HOW: Writes down the thread's number.
 * WAITS: no.
 * Entry: nothing. Exit: the running thread's record.
 */
u16 TitlePadWatchAdapters(void)
{
    struct r_a8_x16 thread = TitleThreadSelf();

    wr8(title_pad_adapter_thread, thread.a);
    return thread.x;
}

/*
 * @routine E0:A4D7 TitlePadWatchAdaptersEnd
 * WHAT IT DOES: Ends the messages about adapters.
 * HOW: Writes 0 as the number of the thread to be told.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitlePadWatchAdaptersEnd(void)
{
    wr8(title_pad_adapter_thread, 0);
}

/* Sends a pad's thread a message about buttons it wants to hear of, if it has a thread that can be told:
   not number 1. X goes on from call to call. */
static u16 tell_thread(u16 pad, u8 number, u8 kind, u32 changed, u32 wanted, u16 x)
{
    enum { FIRST_TOLD = 2 };
    u16 message, buttons, thread;

    if (LO(rd16(PAD_THREAD + pad)) < FIRST_TOLD) {
        return x;
    }
    message = TitleMessageTake(x).x;
    wr8(MESSAGE_SENDER + message, SENDER_PADS);
    wr8(MESSAGE_KIND + message, kind);
    wr8(MESSAGE_PAD + message, number);
    buttons = rd16(changed + pad);
    buttons &= rd16(wanted + pad);
    wr16(MESSAGE_VALUE + message, buttons);
    thread = rd16(PAD_THREAD + pad);
    return TitleMessageSend(thread, message).x;
}

/*
 * @routine E0:A6FF TitlePadReadAll
 * WHAT IT DOES: Reads the five pads, finds what was pressed and let go since the last frame, and sends
 * messages about it to the threads the pads belong to.
 * HOW: Looks for adapters first. The low four bits of a pad's word are 0 for an ordinary pad; if not, it
 * counts as not there, with no buttons held. L, R, Select and Start together, and nothing else, start the
 * game again through the reset vector, C0:8004, whichever pad it is. A message, kind 1 for pressing and 2
 * for letting go, has the pad's number and the buttons.
 * WAITS: no.
 * Entry: X, handed back if the pads are not read. Exit: X, else twice the number of pads.
 */
u16 TitlePadReadAll(u16 x)
{
    enum { RESTART = 0x3030, NOT_BUTTONS = 0x000F };
    u16 record;
    u8 number;

    if ((rd16(title_nmitimen) & PADS_READ_BY_HARDWARE) == 0) {
        return x;
    }
    (void)TitlePadFindAdapters(x);
    record = rd16(title_pads);
    for (number = 0; number < PADS; number++) {
        struct r_a16_x16 read = TitlePadRead((u16)(number * 2));
        u16 held = read.a, before, pressed, released;

        if (held == RESTART) {
            (void)rd16(reset_vector);
            BootRestartFar();
            return x;
        }
        if ((held & NOT_BUTTONS) == 0) {
            before = rd16(PAD_HELD + record);
            pressed = (before ^ held) & held;
            wr16(PAD_PRESSED + record, pressed);
            x = read.x;
            if ((pressed & rd16(PAD_WANT_PRESSED + record)) != 0) {
                x = tell_thread(record, number, KIND_PRESSED, PAD_PRESSED, PAD_WANT_PRESSED, x);
            }
            before = rd16(PAD_HELD + record);
            released = (before ^ held) & (held ^ (u16)~NOT_BUTTONS);
            wr16(PAD_RELEASED + record, released);
            if ((released & rd16(PAD_WANT_RELEASED + record)) != 0) {
                (void)tell_thread(record, number, KIND_RELEASED, PAD_RELEASED, PAD_WANT_RELEASED, x);
            }
            wr8(PAD_CONNECTED + record, 1);
        } else {
            held = 0;
            wr8(PAD_CONNECTED + record, 0);
        }
        wr16(PAD_HELD + record, held);
        record = (u16)(record + PAD_RECORD);
    }
    return PADS * 2;
}
