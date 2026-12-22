/* The title program's controller ports: up to four pads on an adapter, or one. */
#include "som.h"

/* What hangs on the ports, in title_pad_adapters. */
enum { ADAPTER_1 = 0x40, ADAPTER_2 = 0x80 };

/* A message between threads. */
#define MESSAGE_SENDER (title_record_head + 2)
#define MESSAGE_KIND   (title_record_head + 4)
#define MESSAGE_VALUE  (title_record_head + 5)
enum { SENDER_PADS = 0xFE, ADAPTER_CHANGED = 3 };

/* Reads a port up to eight times; 0 as soon as its second line is 0, else 2. */
static u8 second_line(u32 port)
{
    enum { TRIES = 8, SECOND_LINE = 0x02 };
    int i;

    for (i = 0; i < TRIES; i++) {
        if ((rd8(port) & SECOND_LINE) == 0) {
            return 0;
        }
    }
    return SECOND_LINE;
}

/*
 * @routine E0:A4E9 TitlePadFindAdapters
 * WHAT IT DOES: Finds out whether an adapter for more pads hangs on each controller port.
 * HOW: An adapter holds the port's second line up while the pads are latched and lets it go afterwards.
 * Eight reads each are made with the latch on and off. If the answer has changed, the thread that asked for
 * it is sent a message of kind 3 from sender $FE. An original bug: the message's value should be the new
 * answer but is taken from the wrong place in the stack, the processor's flags as they were at the start:
 * 5 when the interrupt calls this, which is what stands here.
 * WAITS: no.
 * Entry: X, which only goes on. Exit: A, of which only the high byte means anything.
 */
u16 TitlePadFindAdapters(u16 x)
{
    enum { ALL_LINES_UP = 0xFF, LATCH = 0xFF, PORTS_HIGH = 0x40, FLAGS_AT_START = 0x05 };
    u8 found;
    struct r_a16_x16 message, sent;

    wr8(WRIO, ALL_LINES_UP);
    wr8(JOYSER0, LATCH);
    found = second_line(JOYSER0);
    found |= (u8)(second_line(JOYSER1) << 1);
    wr8(JOYSER0, 0);
    if (second_line(JOYSER0) != 0) {
        found &= (u8)~(ADAPTER_1 >> 5);
    }
    if (second_line(JOYSER1) != 0) {
        found &= (u8)~(ADAPTER_2 >> 5);
    }
    found = (u8)(found << 5);
    if (found == rd8(title_pad_adapters)) {
        return W(PORTS_HIGH, found);
    }
    wr8(title_pad_adapters, found);
    if (rd8(title_pad_adapter_thread) == 0) {
        return W(PORTS_HIGH, 0);
    }
    message = TitleMessageTake(x);
    wr8(MESSAGE_SENDER + message.x, SENDER_PADS);
    wr8(MESSAGE_KIND + message.x, ADAPTER_CHANGED);
    wr8(MESSAGE_VALUE + message.x, FLAGS_AT_START);
    sent = TitleMessageSend(W(HI(message.a), rd8(title_pad_adapter_thread)), message.x);
    return W(HI(sent.a), rd8(title_pad_adapters));
}

/* Reads 16 bits off both lines of a port by hand: two pads at once. */
static u16 read_pair(u32 port, u8 select)
{
    enum { ALL_LINES_UP = 0xFF, BUTTONS = 16 };
    u16 first = 0, second = 0;
    int i;

    wr8(WRIO, select);
    for (i = 0; i < BUTTONS; i++) {
        u8 lines = rd8(port);

        first = (u16)(first << 1 | (lines & 1));
        second = (u16)(second << 1 | (lines >> 1 & 1));
    }
    wr8(WRIO, ALL_LINES_UP);
    wr16(title_pad_second_lost, second);
    return first;
}

/*
 * @routine E0:A573 TitlePadPort1First
 * WHAT IT DOES: Gives the buttons of the first pad on port 1's adapter.
 * HOW: The hardware has read them. A 0 is written as the second pad's word, but to $0094 in bank 0, while
 * the next routine looks in bank 7F: an original bug without harm, since nothing is put there.
 * WAITS: no.
 * Entry: nothing. Exit: the buttons.
 */
u16 TitlePadPort1First(void)
{
    u16 buttons = rd16(JOY1L);

    wr16(title_pad_second_lost, 0);
    return buttons;
}

/*
 * @routine E0:A5A4 TitlePadPort1Second
 * WHAT IT DOES: Gives the buttons of the second pad on port 1's adapter.
 * HOW: What the hardware has read off the port's second line, together with title_pad_second.
 * WAITS: no.
 * Entry: nothing. Exit: the buttons.
 */
u16 TitlePadPort1Second(void)
{
    u16 buttons = rd16(JOY3L);

    return buttons | rd16(title_pad_second);
}

/*
 * @routine E0:A5B2 TitlePadPort1Third
 * WHAT IT DOES: Gives the buttons of the third pad on port 1's adapter.
 * HOW: Has the adapter show its other two pads and reads both bit by bit. The fourth pad's word goes to
 * $0094 in bank 0, while the routine for that pad looks in bank 7F: an original bug.
 * WAITS: no.
 * Entry: nothing. Exit: the buttons.
 */
u16 TitlePadPort1Third(void)
{
    return read_pair(JOYSER0, 0xBF);
}

/*
 * @routine E0:A603 TitlePadPort1Fourth
 * WHAT IT DOES: Means to give the buttons of the fourth pad on port 1's adapter.
 * HOW: Hands back title_pad_second, where nothing has put them.
 * WAITS: no.
 * Entry: nothing. Exit: that word.
 */
u16 TitlePadPort1Fourth(void)
{
    return rd16(title_pad_second);
}

/*
 * @routine E0:A615 TitlePadPort2First
 * WHAT IT DOES: Gives the buttons of the first pad on port 2's adapter.
 * HOW: As for port 1, with the same 0 written in bank 0.
 * WAITS: no.
 * Entry: nothing. Exit: the buttons.
 */
u16 TitlePadPort2First(void)
{
    u16 buttons = rd16(JOY2L);

    wr16(title_pad_second_lost, 0);
    return buttons;
}

/*
 * @routine E0:A646 TitlePadPort2Second
 * WHAT IT DOES: Gives the buttons of the second pad on port 2's adapter.
 * HOW: What the hardware has read off the port's second line, together with title_pad_second.
 * WAITS: no.
 * Entry: nothing. Exit: the buttons.
 */
u16 TitlePadPort2Second(void)
{
    u16 buttons = rd16(JOY4L);

    return buttons | rd16(title_pad_second);
}

/*
 * @routine E0:A654 TitlePadPort2Third
 * WHAT IT DOES: Gives the buttons of the third pad on port 2's adapter.
 * HOW: As for port 1, with the same bug about the fourth pad.
 * WAITS: no.
 * Entry: nothing. Exit: the buttons.
 */
u16 TitlePadPort2Third(void)
{
    return read_pair(JOYSER1, 0x7F);
}

/*
 * @routine E0:A6A5 TitlePadPort2Fourth
 * WHAT IT DOES: Means to give the buttons of the fourth pad on port 2's adapter.
 * HOW: Hands back title_pad_second, where nothing has put them.
 * WAITS: no.
 * Entry: nothing. Exit: that word.
 */
u16 TitlePadPort2Fourth(void)
{
    return rd16(title_pad_second);
}

/*
 * @routine E0:A6B7 TitlePadRead
 * WHAT IT DOES: Gives the buttons of one of up to five pads.
 * HOW: With an adapter on port 1 the first four are its pads and the fifth is the pad on port 2, whose own
 * adapter is not asked for then. With one on port 2 alone the first is the pad on port 1 and the others are
 * that adapter's. Without any there are two, and for the others it gives 1, which no pad does.
 * WAITS: no.
 * Entry: twice the pad's number. Exit: the buttons; X as it is counted from the port.
 */
struct r_a16_x16 TitlePadRead(u16 pad)
{
    enum { ADAPTER_PADS = 4 * 2, NO_PAD = 0x0001 };
    u8 adapters = rd8(title_pad_adapters);

    if ((adapters & ADAPTER_1) != 0) {
        if (pad < ADAPTER_PADS) {
            return (struct r_a16_x16){ TitlePadPort1Table(pad), pad };
        }
        pad = (u16)(pad - (ADAPTER_PADS - 2));
        adapters = LO(pad); /* the original tests the pad's number from here on */
    }
    if (pad != 0 && (adapters & ADAPTER_2) != 0) {
        pad = (u16)(pad - 2);
        return (struct r_a16_x16){ TitlePadPort2Table(pad), pad };
    }
    if (pad <= 2) {
        return (struct r_a16_x16){ rd16(JOY1L + pad), pad };
    }
    return (struct r_a16_x16){ NO_PAD, pad };
}

/*
 * @routine E0:A814 TitlePadAdapters
 * WHAT IT DOES: Tells which controller ports have an adapter.
 * HOW: Hands back what TitlePadFindAdapters found last.
 * WAITS: no.
 * Entry: nothing. Exit: bit 6 for port 1, bit 7 for port 2.
 */
u8 TitlePadAdapters(void)
{
    return rd8(title_pad_adapters);
}
