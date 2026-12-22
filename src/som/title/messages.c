/* The messages the title program's threads send each other. */
#include "som.h"

/* A message, eight bytes, 256 of them from the address in title_messages. */
#define MESSAGE_NEXT       title_record_head /* once taken: the number of the thread that reads it */
#define MESSAGE_SENDER     (title_record_head + 2)
#define MESSAGE_SENDER_END (title_record_head + 3) /* the byte after it, not used */
enum { MESSAGES = 256, MESSAGE_BYTES = 8 };

/* In a thread's record: its first message, 0 for none, POKED if it was woken without one. */
#define THREAD_INBOX (title_record_head + 10)
enum { POKED = 0xFFFF, SENT = 0xFFFF };

/*
 * @routine E0:B129 TitleMessageInit
 * WHAT IT DOES: Makes the pool of 256 messages, all free.
 * HOW: Takes 2,048 bytes filled with 0 and links the messages in a row, the last with 0.
 * WAITS: no.
 * Entry: A, whose high byte goes on to the memory routine. Exit: A, of which only the high byte means
 * anything: that of the last message's address.
 */
u16 TitleMessageInit(u16 a)
{
    u16 message = TitleMemoryTakeFilled(W(HI(a), 0), MESSAGES * MESSAGE_BYTES);
    int i;

    wr16(title_messages, message);
    wr16(title_messages_free, message);
    for (i = 0; i < MESSAGES - 1; i++) {
        u16 next = (u16)(message + MESSAGE_BYTES);

        wr16(MESSAGE_NEXT + message, next);
        message = next;
    }
    wr16(MESSAGE_NEXT + message, 0);
    return message;
}

/*
 * @routine E0:B15A TitleMessageFreePool
 * WHAT IT DOES: Gives back the memory of the messages.
 * HOW: Hands the pool's address to the memory routine. Nothing in the program calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleMessageFreePool(void)
{
    TitleMemoryGive(rd16(title_messages));
}

/*
 * @routine E0:B16F TitleMessageGiveThread
 * WHAT IT DOES: Gives back all messages that a thread had taken and not given back when it ended.
 * HOW: Goes through all 256. A message that was taken has its reader's number where the link was.
 * WAITS: no.
 * Entry: the thread's number in the low byte; X is not used. Exit: nothing.
 */
void TitleMessageGiveThread(u16 a, u16 x)
{
    u16 reader = LO(a), message = rd16(title_messages);
    int i;

    (void)x;
    for (i = 0; i < MESSAGES; i++) {
        if (rd16(MESSAGE_NEXT + message) == reader) {
            (void)TitleMessageGive(reader, message);
        }
        message = (u16)(message + MESSAGE_BYTES);
    }
}

/*
 * @routine E0:B1A9 TitleMessageTake
 * WHAT IT DOES: Takes a free message and signs it with the running thread's number.
 * HOW: The first one of the free list, with interrupts off. The sender is stored as a word whose high byte
 * is left over from the link; the word of 0 stored one byte further covers it and clears the value's low
 * byte. An empty pool is not noticed: the message is then the one at address 0.
 * WAITS: no.
 * Entry: X, not used. Exit: A, of which only the high byte means anything, and the message's address in bank
 * 7F.
 */
struct r_a16_x16 TitleMessageTake(u16 x)
{
    struct r_a16_x16 taken;
    u16 next;

    (void)x;
    taken.x = rd16(title_messages_free);
    next = rd16(MESSAGE_NEXT + taken.x);
    wr16(title_messages_free, next);
    wr16(MESSAGE_NEXT + taken.x, 0);
    taken.a = W(HI(next), TitleThreadSelf().a);
    wr16(MESSAGE_SENDER + taken.x, taken.a);
    wr16(MESSAGE_SENDER_END + taken.x, 0);
    return taken;
}

/*
 * @routine E0:B1DD TitleMessageGive
 * WHAT IT DOES: Gives a message back.
 * HOW: Puts it at the head of the free list and clears its sender, with interrupts off. Addresses 0 and
 * $FFFF, which stand for no message, are passed over.
 * WAITS: no.
 * Entry: A, handed back if there is nothing to do, and the message's address in bank 7F. Exit: A, of which
 * only the high byte means anything.
 */
u16 TitleMessageGive(u16 a, u16 message)
{
    u16 first;

    if (message == 0 || message == POKED) {
        return a;
    }
    first = rd16(title_messages_free);
    wr16(MESSAGE_NEXT + message, first);
    wr8(MESSAGE_SENDER + message, 0);
    wr16(title_messages_free, message);
    return first;
}

/*
 * @routine E0:B20B TitleMessageUnlink
 * WHAT IT DOES: Takes the first message off a list for the running thread.
 * HOW: Writes the thread's number over the link to the next one, by which the message is found again if the
 * thread ends. $FFFF, the mark of a thread woken without a message, counts as an empty list.
 * WAITS: no.
 * Entry: the first message's address in bank 7F, 0 or $FFFF. Exit: A the next message or 0, X the message or
 * 0.
 */
struct r_a16_x16 TitleMessageUnlink(u16 message)
{
    struct r_a16_x16 taken = { 0, 0 };

    if (message != 0 && message != POKED) {
        taken.a = rd16(MESSAGE_NEXT + message);
        taken.x = message;
        wr16(MESSAGE_NEXT + message, TitleThreadSelf().a);
    }
    return taken;
}

/*
 * @routine E0:B23A TitleMessageGiveList
 * WHAT IT DOES: Gives back all messages that wait in a list, for a thread that has ended.
 * HOW: Takes them off one by one, with interrupts off.
 * WAITS: no.
 * Entry: the first message's address in bank 7F, 0 or $FFFF. Exit: nothing.
 */
void TitleMessageGiveList(u16 message)
{
    do {
        struct r_a16_x16 taken = TitleMessageUnlink(message);

        (void)TitleMessageGive(taken.a, taken.x);
        message = taken.a;
    } while (message != 0);
}

/*
 * @routine E0:B258 TitleMessageSend
 * WHAT IT DOES: Sends a message to a thread.
 * HOW: Puts it at the end of the thread's list. If the list was empty the thread may be asleep and is woken.
 * Interrupts are off meanwhile. A message to a thread that is no more is lost to the pool.
 * WAITS: no.
 * Entry: the thread's number in the low byte, the message's address in bank 7F. Exit: A $FFFF if it was sent,
 * 0 if there is no such thread, and X the woken thread's record or 0.
 */
struct r_a16_x16 TitleMessageSend(u16 a, u16 message)
{
    struct r_a16_x16 sent = { 0, 0 };
    u16 thread, last, next;

    wr16(MESSAGE_NEXT + message, 0);
    thread = TitleThreadFind(a, message).x;
    if (thread == 0) {
        return sent;
    }
    last = rd16(THREAD_INBOX + thread);
    if (last == 0 || last == POKED) {
        wr16(THREAD_INBOX + thread, message);
        sent.x = TitleThreadWake(message, thread).x;
    } else {
        while ((next = rd16(MESSAGE_NEXT + last)) != 0) {
            last = next;
        }
        wr16(MESSAGE_NEXT + last, message);
    }
    sent.a = SENT;
    return sent;
}

/*
 * @routine E0:B2AB TitleMessageSendFirst
 * WHAT IT DOES: Puts a message back at the front of a thread's list. The interrupt does this with one that
 * came while it let the threads take turns.
 * HOW: As TitleMessageSend, but the message goes before the others.
 * WAITS: no.
 * Entry: the thread's number in the low byte, the message's address in bank 7F. Exit: nothing.
 */
void TitleMessageSendFirst(u16 a, u16 message)
{
    u16 thread, first;

    wr16(MESSAGE_NEXT + message, 0);
    thread = TitleThreadFind(a, message).x;
    if (thread == 0) {
        return;
    }
    first = rd16(THREAD_INBOX + thread);
    wr16(THREAD_INBOX + thread, message);
    if (first == 0 || first == POKED) {
        (void)TitleThreadWake(message, thread);
    } else {
        wr16(MESSAGE_NEXT + message, first);
    }
}

/*
 * @routine E0:B2FB TitleMessageWait
 * WHAT IT DOES: Puts the running thread to sleep until a message comes.
 * HOW: Gives way to the other threads again and again until it comes back with a message.
 * WAITS: for a message.
 * Entry: nothing. Exit: the message's address in bank 7F, in X and in A.
 */
struct r_a16_x16 TitleMessageWait(void)
{
    struct r_a16_x16 got;

    do {
        got.x = TitleThreadSwitch().x;
    } while (got.x == 0);
    got.a = got.x;
    return got;
}
