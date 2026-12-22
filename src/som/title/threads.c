/* The title program's threads: whose turn it is, giving way, and what becomes of a thread that ends. */
#include "som.h"

/* A thread's record, 16 bytes in bank 7F, 20 of them from the address in title_threads. */
#define THREAD_NEXT     title_record_head /* the next in the list it is in, 0 for none */
#define THREAD_STATE    (title_record_head + 2)
#define THREAD_PRIORITY (title_record_head + 3) /* the lower the number, the sooner its turn */
#define THREAD_NUMBER   (title_record_head + 4) /* 2 to 21 */
#define THREAD_STACK    (title_record_head + 6) /* the stack pointer while it does not run */
#define THREAD_MEMORY   (title_record_head + 8) /* a block of memory of its own, 0 for none */
#define THREAD_MESSAGES (title_record_head + 10) /* the first message for it, 0 for none, $FFFF to be woken without one */
enum { THREADS = 20, THREAD_RECORD = 16 };
enum { RUNS = 1, READY = 2, WAITS = 4, IS_NEW = 8, TO_END = 16 };

/* A byte for each stack that is not 0 while it is in use. The stacks are the pages from $0200 on. */
enum { STACKS_USED = 0x00AA };

/* The thread that waits for all others to end: its description in bank 7E. */
enum { LAST_THREAD = VER(0x600A, 0x601B), LAST_THREAD_BANK = 0x7E };

/* What lies at the top of a thread's stack page. */
enum { STACK_TOP = 0xF6, ROUTINE_AT = 0xF7, AFTER_AT = 0xFA, END_ROUTINE_AT = 0xFD };

/*
 * @routine E0:A826 TitleThreadInit
 * WHAT IT DOES: Gets the memory for the threads and empties all their lists.
 * HOW: The 20 records are chained into the list of free ones. A copy of a 0 onto the next byte, 19 times,
 * clears the marks of the stacks in use.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleThreadInit(void)
{
    u16 record = TitleMemoryTakeFilled(0x0000, THREADS * THREAD_RECORD);
    int i;

    wr16(title_threads, record);
    wr16(title_threads_free, record);
    for (i = 0; i < THREADS - 1; i++) {
        u16 next = (u16)(record + THREAD_RECORD);

        wr16(THREAD_NEXT + record, next);
        record = next;
    }
    wr16(title_threads_ready, 0);
    wr16(title_threads_waiting, 0);
    wr16(title_stacks_used, 0);
    (void)TitleMemoryCopyUp(THREADS - 1, STACKS_USED, STACKS_USED + 1);
    wr16(title_thread_running, 0);
    wr16(title_threads_ready, 0);
    wr16(title_threads_waiting, 0);
}

/*
 * @routine E0:A87A TitleThreadFree
 * WHAT IT DOES: Gives the memory of the threads back.
 * HOW: Hands its address to the memory routine. Nothing in the program calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleThreadFree(void)
{
    TitleMemoryGive(rd16(title_threads));
}

/* Makes the thread that waits for the others and notes its number. */
static u16 make_last_thread(u8 a_high)
{
    u16 thread = TitleThreadMake(W(a_high, LAST_THREAD_BANK), LAST_THREAD);

    wr8(title_last_thread, rd8(THREAD_NUMBER + thread));
    return thread;
}

/*
 * @routine E0:A88F TitleThreadRunAll
 * WHAT IT DOES: Runs the threads until the last of them has ended.
 * HOW: Switches the interrupt on, keeps the stack pointer, puts a thread that waits for all others in front
 * of the ready ones and goes to it. That one comes back here through the kept stack pointer.
 * WAITS: until all threads have ended.
 * Entry: nothing. Exit: X means nothing; the caller goes on.
 */
struct r_x16_drop TitleThreadRunAll(void)
{
    u16 stack, thread;

    TitleInterruptStart();
    stack = stack_now();
    wr16(title_main_stack, stack);
    thread = make_last_thread(HI(stack));
    wr16(THREAD_NEXT + thread, rd16(title_threads_ready));
    return (struct r_x16_drop){ TitleThreadGoOn(thread).x, false };
}

/*
 * @routine E0:A8BE TitleThreadLast
 * WHAT IT DOES: The thread that waits for all others and then ends the program's threads.
 * HOW: Gives way as long as title_threads_alive counts any threads. Then it goes back to the stack that
 * TitleThreadRunAll kept, switches the interrupt off and returns to that one's caller.
 * WAITS: until all threads have ended.
 * Entry: nothing. Exit: nothing.
 */
void TitleThreadLast(void)
{
    do {
        (void)TitleThreadWait(0);
    } while (rd16(title_threads_alive) != 0);
    stack_switch(rd16(title_main_stack));
    TitleInterruptStop();
}

/*
 * @routine E0:A8D6 TitleThreadMakeReady
 * WHAT IT DOES: Puts a thread in the list of those that are ready to run.
 * HOW: Before the first one whose priority is a higher number, so behind those of its own.
 * WAITS: no.
 * Entry: the thread's record. Exit: the record after it, of which only the high byte means anything, and
 * its own.
 */
struct r_a16_x16 TitleThreadMakeReady(u16 thread)
{
    enum { READY_LIST = 0x00A0 };
    u8 priority = rd8(THREAD_PRIORITY + thread);
    u16 before = READY_LIST;
    u16 next = rd16(THREAD_NEXT + before);

    while (next != 0 && priority >= rd8(THREAD_PRIORITY + next)) {
        before = next;
        next = rd16(THREAD_NEXT + before);
    }
    next = rd16(THREAD_NEXT + before);
    wr16(THREAD_NEXT + before, thread);
    wr16(THREAD_NEXT + thread, next);
    return (struct r_a16_x16){ next, thread };
}

/*
 * @routine E0:A90D TitleThreadSwitchFar
 * WHAT IT DOES: Lets another thread run.
 * HOW: A far door to TitleThreadSwitch. Nothing in the program calls it.
 * WAITS: for the thread's next turn.
 * Entry: nothing. Exit: nothing.
 */
void TitleThreadSwitchFar(void)
{
    (void)TitleThreadSwitch();
}

/*
 * @routine E0:A911 TitleThreadSwitch
 * WHAT IT DOES: Lets another thread run, and returns when the running one has its next turn.
 * HOW: Keeps its stack pointer. If it has a message, or only wants to be woken, it goes back among the
 * ready ones by its priority; if not, it goes to the head of the list of those that wait for a message.
 * WAITS: for the thread's next turn.
 * Entry: nothing. Exit: X the message, 0 if there was none; A, of which only the high byte means anything.
 */
struct r_a16_x16_drop TitleThreadSwitch(void)
{
    u16 thread = rd16(title_thread_running);
    u16 a;
    struct r_a16_x16 message;

    wr16(THREAD_STACK + thread, stack_now());
    if (rd16(THREAD_MESSAGES + thread) != 0) {
        wr8(THREAD_STATE + thread, READY);
        a = TitleThreadMakeReady(thread).a;
    } else {
        wr8(THREAD_STATE + thread, WAITS);
        a = rd16(title_threads_waiting);
        wr16(THREAD_NEXT + thread, a);
        wr16(title_threads_waiting, thread);
    }
    message = TitleThreadRunNext(a);
    return (struct r_a16_x16_drop){ message.a, message.x, false };
}

/*
 * @routine E0:A948 TitleThreadRunNext
 * WHAT IT DOES: Goes to the first thread that is ready.
 * HOW: If none is, it makes one more of the kind that waits for all others.
 * WAITS: until the thread that gave way has its next turn.
 * Entry: A, whose high byte goes on. Exit: as from TitleThreadGoOn.
 */
struct r_a16_x16 TitleThreadRunNext(u16 a)
{
    u16 thread = rd16(title_threads_ready);

    if (thread == 0) {
        thread = make_last_thread(HI(a));
    }
    return TitleThreadGoOn(thread);
}

/* Lets interrupts in for a moment. */
static void let_interrupts_in(void)
{
    (void)inc8(title_interrupts_let_in);
    (void)dec8(title_interrupts_let_in);
}

/*
 * @routine E0:A961 TitleThreadGoOn
 * WHAT IT DOES: Takes the first thread off the ready list and goes on with it.
 * HOW: Changes to its stack. A thread that gave way gets its next message, which leaves its list, and
 * returns from where it gave way. A new one is started: its routine's address lies on its stack. One that
 * is to end has its end routine's address copied over that, and a fresh stack with it. In both of these
 * interrupts are let in and title_interrupts_let_in is raised meanwhile.
 * WAITS: until the thread that gave way has its next turn.
 * Entry: the thread's record. Exit: X the message, 0 if there was none; A, of which only the high byte
 * means anything.
 */
struct r_a16_x16 TitleThreadGoOn(u16 thread)
{
    struct r_a16_x16 message;
    u16 stack, page;
    u8 state;

    wr16(title_threads_ready, rd16(THREAD_NEXT + thread));
    wr16(THREAD_NEXT + thread, 0);
    wr16(title_thread_running, thread);
    stack = rd16(THREAD_STACK + thread);
    stack_switch(stack);
    state = rd8(THREAD_STATE + thread);
    if (state == IS_NEW) {
        wr8(THREAD_STATE + thread, RUNS);
        let_interrupts_in();
        stack_enter(stack);
        return (struct r_a16_x16){ stack, thread };
    }
    if (state == TO_END) {
        page = stack & 0xFF00;
        stack = (u16)(page + STACK_TOP);
        stack_switch(stack);
        wr16(DP(page, ROUTINE_AT), rd16(DP(page, END_ROUTINE_AT)));
        wr8(DP(page, ROUTINE_AT + 2), rd8(DP(page, END_ROUTINE_AT + 2)));
        wr8(THREAD_STATE + thread, RUNS);
        let_interrupts_in();
        stack_enter(stack);
        return (struct r_a16_x16){ stack, thread };
    }
    wr8(THREAD_STATE + thread, RUNS);
    message = TitleMessageUnlink(rd16(THREAD_MESSAGES + thread));
    wr16(THREAD_MESSAGES + rd16(title_thread_running), message.a);
    return message;
}

/*
 * @routine E0:A9C7 TitleThreadBury
 * WHAT IT DOES: Gives back all that a thread held which has ended, one thread a call.
 * HOW: Takes the first off the list of ended ones. Its number is given to the routines that look for what
 * belongs to it: memory, timers and messages it had taken. Then the messages sent to it and its own block
 * of memory go back, and at last its stack and its record.
 * WAITS: no.
 * Entry: X is not used. Exit: nothing.
 */
void TitleThreadBury(u16 x)
{
    u16 thread = rd16(title_threads_ended);
    u16 memory;

    (void)x;
    if (thread == 0) {
        return;
    }
    wr16(title_threads_ended, rd16(THREAD_NEXT + thread));
    TitleMemoryGiveThread(rd16(THREAD_NUMBER + thread), thread);
    TitleTimerGiveThread(rd16(THREAD_NUMBER + thread));
    TitleMessageGiveList(rd16(THREAD_MESSAGES + thread));
    TitleMessageGiveThread(rd16(THREAD_NUMBER + thread), thread);
    memory = rd16(THREAD_MEMORY + thread);
    if (memory != 0) {
        TitleMemoryGive(memory);
    }
    wr16(THREAD_STATE + thread, 0);
    wr16(THREAD_NUMBER + thread, 0);
    TitleThreadGiveRecord(thread);
}

/*
 * @routine E0:AA22 TitleThreadFinished
 * WHAT IT DOES: Where a thread's routine returns to: ends the thread and goes on with the next.
 * HOW: Its record goes to the head of the list of ended ones, which the interrupt works off, and the count
 * of threads goes down. Its address lies on each stack above the routine's own.
 * WAITS: it does not come back.
 * Entry: nothing. Exit: does not return.
 */
void TitleThreadFinished(void)
{
    u16 thread = rd16(title_thread_running);
    u16 ended;

    wr8(THREAD_STATE + thread, TO_END);
    ended = rd16(title_threads_ended);
    wr16(THREAD_NEXT + thread, ended);
    wr16(title_threads_ended, thread);
    (void)dec16(title_threads_alive);
    (void)TitleThreadRunNext(ended);
}

/*
 * @routine E0:AA42 TitleThreadFillStack
 * WHAT IT DOES: Lays the three addresses on a new thread's stack that it returns through.
 * HOW: Each is one less than where the return goes: the thread's routine, then TitleThreadFinished in work
 * RAM, then the routine that is run if the thread is to end early. The first and the last share their bank.
 * WAITS: no.
 * Entry: the stack's page; in bank 0 the thread's description: its routine, 24 bits, its priority, and the
 * end routine's address. Exit: nothing.
 */
void TitleThreadFillStack(u16 page, u16 description)
{
    enum { THREAD_END_AT = 0xAA22, PROGRAM_BANK = 0x7E };
    u8 bank;

    wr16(title_stack_finish + page, THREAD_END_AT - 1);
    wr16(title_stack_routine + page, (u16)(rd16(AT(0x00, description)) - 1));
    wr16(title_stack_early_end + page, (u16)(rd16(AT(0x00, description + 4)) - 1));
    wr8(title_stack_finish + 2 + page, PROGRAM_BANK);
    bank = rd8(AT(0x00, description + 2));
    wr8(title_stack_routine + 2 + page, bank);
    wr8(title_stack_early_end + 2 + page, bank);
}

/*
 * @routine E0:AA77 TitleThreadTakeStack
 * WHAT IT DOES: Gives a new thread a number and a stack.
 * HOW: The first of the 20 stacks that is not in use is marked with the number of the thread that asks.
 * The new thread's number is 2 for the first stack and so on, and its stack is the page of that number,
 * used from $F6 down.
 * WAITS: no.
 * Entry: the number of the thread that asks, in the low byte; the new thread's record; its description in
 * bank 0. Exit: the record, or 0 if all stacks are in use.
 */
u16 TitleThreadTakeStack(u16 parent, u16 thread, u16 description)
{
    enum { FIRST_NUMBER = 2 };
    int i;

    for (i = 0; i < THREADS; i++) {
        if (rd8(title_record_head + STACKS_USED + (u32)i) == 0) {
            u8 number = (u8)(i + FIRST_NUMBER);
            u16 page = W(number, 0);

            wr8(title_record_head + STACKS_USED + (u32)i, LO(parent));
            wr8(THREAD_NUMBER + thread, number);
            wr16(THREAD_STACK + thread, page + STACK_TOP);
            TitleThreadFillStack(page, description);
            return thread;
        }
    }
    return 0;
}
