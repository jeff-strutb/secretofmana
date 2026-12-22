/* The title program's threads: their records, making and ending one, and finding one by its number. */
#include "som.h"

/* A thread's record, 16 bytes, 20 of them from the address in title_threads. */
#define THREAD_NEXT     title_record_head
#define THREAD_STATE    (title_record_head + 2)
#define THREAD_PRIORITY (title_record_head + 3)
#define THREAD_NUMBER   (title_record_head + 4)
#define THREAD_PARENT   (title_record_head + 5)
#define THREAD_STACK    (title_record_head + 6) /* the stack pointer while others run */
#define THREAD_MEMORY   (title_record_head + 8)
#define THREAD_TIMER    (title_record_head + 12)
enum { THREADS = 20, THREAD_RECORD = 16, FIRST_THREAD = 1 };
enum {
    STATE_READY = 0x02,
    STATE_WAITS = 0x04,
    STATE_NEW = 0x08,
    STATE_RESTART = 0x10,
    STATE_LOST = 0x80
};

/* The list of threads that wait for a message starts here, laid out like the first word of a record. */
enum { WAITING_LIST = 0x00A2 };

/* What a new thread is made from: ten bytes, here at their places in the frame. */
enum { PLAN_BYTES = 10, PLAN = 4, PLAN_PRIORITY = PLAN + 3, PLAN_MEMORY = PLAN + 8, FRAME = 14 };

/*
 * @routine E0:AAD7 TitleThreadGiveRecord
 * WHAT IT DOES: Gives back the record and the stack of a thread that has ended.
 * HOW: The high byte of the kept stack pointer, less 2, says which of the 20 stacks it had; that stack's
 * mark is cleared. The record goes to the head of the list of free ones.
 * WAITS: no.
 * Entry: the record's address in bank 7F. Exit: nothing.
 */
void TitleThreadGiveRecord(u16 thread)
{
    u16 stack = (u16)(rd16(THREAD_STACK + thread) - 0x0200);

    wr8(title_record_head + (u16)(HI(stack) + PTR(title_stacks_used)), 0);
    wr16(THREAD_NEXT + thread, rd16(title_threads_free));
    wr16(title_threads_free, thread);
}

/*
 * @routine E0:AAFF TitleThreadMake
 * WHAT IT DOES: Makes a thread from its plan, without putting it in the list of those ready to run.
 * HOW: The plan is ten bytes: the 24-bit address where it starts, its priority, the address of what it does
 * at its end, two bytes not used here, and how much memory it wants. It is copied to the stack, since the
 * helpers read it there. The record comes off the free list; the parent is the running thread, or 1 when
 * none runs yet; TitleThreadTakeStack finds a stack and a number. The thread gets a timer and, if it wants some, memory.
 * That memory is filled with the low byte of the timer's address, which is what A happens to hold. If no
 * stack is free the address handed back by TitleThreadTakeStack is 0, and state and priority land at $7F:0002.
 * WAITS: no.
 * Entry: the plan's bank in the low byte, its address. Exit: the record's address in bank 7F, or 0 if no
 * record is free.
 */
u16 TitleThreadMake(u16 a, u16 plan)
{
    u16 frame = frame_take(FRAME);
    u16 thread, timer, memory, at;
    u8 parent, number;

    TitleMemoryCopyFar((u16)(frame + PLAN), 0, plan, LO(a), PLAN_BYTES);
    thread = rd16(title_threads_free);
    if (thread != 0) {
        u16 running;

        wr16(title_threads_free, rd16(THREAD_NEXT + thread));
        wr16(THREAD_NEXT + thread, 0);
        parent = FIRST_THREAD;
        running = rd16(title_thread_running);
        if (running != 0) {
            parent = rd8(THREAD_NUMBER + running);
        }
        wr8(THREAD_PARENT + thread, parent);
        parent = rd8(THREAD_PARENT + thread);
        at = TitleThreadTakeStack(W(HI(frame + PLAN), parent), thread, (u16)(frame + PLAN));
        wr8(THREAD_PRIORITY + at, rd8(frame + PLAN_PRIORITY));
        wr8(THREAD_STATE + at, STATE_NEW);
        number = rd8(THREAD_NUMBER + at);
        timer = TitleTimerTake(number);
        wr16(THREAD_TIMER + thread, timer);
        memory = rd16(frame + PLAN_MEMORY);
        if (memory != 0) {
            memory = TitleMemoryTakeFilled(timer, memory);
        }
        wr16(THREAD_MEMORY + thread, memory);
    }
    frame_give(FRAME);
    return thread;
}

/*
 * @routine E0:AB88 TitleThreadStart
 * WHAT IT DOES: Makes a thread and lets it run when its turn comes.
 * HOW: TitleThreadMake makes it, TitleThreadMakeReady puts it in the list of the ready by its priority, and the count of
 * threads goes up. Interrupts are off meanwhile.
 * WAITS: no.
 * Entry: the plan's bank in the low byte, its address. Exit: A the thread's number, with its parent's in the
 * high byte, and X the record's address; both 0 if no record was free.
 */
struct r_a16_x16 TitleThreadStart(u16 a, u16 plan)
{
    struct r_a16_x16 made = { 0, TitleThreadMake(a, plan) };

    if (made.x != 0) {
        made.x = TitleThreadMakeReady(made.x).x;
        made.a = rd16(THREAD_NUMBER + made.x);
        inc16(title_threads_alive);
    }
    return made;
}

/*
 * @routine E0:AC69 TitleThreadWake
 * WHAT IT DOES: Makes a thread ready to run if it waits for a message.
 * HOW: Looks it up in the list of the waiting, takes it out and puts it among the ready. A thread that
 * should be in the list and is not is marked $80 and left alone.
 * WAITS: no.
 * Entry: A, handed back in part, and the record's address in bank 7F. Exit: A, of which only the high byte
 * means anything, and the record's address.
 */
struct r_a16_x16 TitleThreadWake(u16 a, u16 thread)
{
    struct r_a16_x16 left = { a, thread };
    u8 state = rd8(THREAD_STATE + thread);
    u16 before = WAITING_LIST;

    if (state != STATE_WAITS) {
        left.a = W(HI(a), state);
        return left;
    }
    while (rd16(THREAD_NEXT + before) != thread) {
        before = rd16(THREAD_NEXT + before);
        if (before == 0) {
            wr8(THREAD_STATE + thread, STATE_LOST);
            left.a = W(HI(thread), STATE_LOST);
            return left;
        }
    }
    wr16(THREAD_NEXT + before, rd16(THREAD_NEXT + thread));
    wr8(THREAD_STATE + thread, STATE_READY);
    return TitleThreadMakeReady(thread);
}

/*
 * @routine E0:ACAC TitleThreadEnd
 * WHAT IT DOES: Has a thread end.
 * HOW: Finds it by its number, wakes it if it waits, and marks it $10: when its turn comes it goes on with
 * the routine its plan names for the end instead of where it left off. Interrupts are off meanwhile.
 * WAITS: no.
 * Entry: the thread's number in the low byte; X is not used. Exit: A, of which only the high byte means
 * anything, and the record's address, or 0 if there is no such thread.
 */
struct r_a16_x16 TitleThreadEnd(u16 a, u16 x)
{
    struct r_a16_x16 found = TitleThreadFind(a, x);

    if (found.x != 0) {
        found = TitleThreadWake(found.a, found.x);
        wr8(THREAD_STATE + found.x, STATE_RESTART);
        found.a = W(HI(found.a), STATE_RESTART);
    }
    return found;
}

/*
 * @routine E0:ACD0 TitleThreadParent
 * WHAT IT DOES: Says which thread started the running one.
 * HOW: Reads its record. Before the first thread runs the answer is 1.
 * WAITS: no.
 * Entry: nothing. Exit: the parent's number, and the running thread's record or 0.
 */
struct r_a8_x16 TitleThreadParent(void)
{
    struct r_a8_x16 parent = { FIRST_THREAD, rd16(title_thread_running) };

    if (parent.x != 0) {
        parent.a = rd8(THREAD_PARENT + parent.x);
    }
    return parent;
}

/*
 * @routine E0:ACE9 TitleThreadSelf
 * WHAT IT DOES: Gives the number of the running thread.
 * HOW: Reads its record. Before the first thread runs the answer is 1.
 * WAITS: no.
 * Entry: nothing. Exit: the number, and the running thread's record or 0.
 */
struct r_a8_x16 TitleThreadSelf(void)
{
    struct r_a8_x16 self = { FIRST_THREAD, rd16(title_thread_running) };

    if (self.x != 0) {
        self.a = rd8(THREAD_NUMBER + self.x);
    }
    return self;
}

/*
 * @routine E0:AD02 TitleThreadFind
 * WHAT IT DOES: Finds a thread's record by its number.
 * HOW: Looks through all 20. Number 0 is nobody's, a free record has it.
 * WAITS: no.
 * Entry: the number in the low byte; X is not used. Exit: A, of which only the high byte means anything, and
 * the record's address in bank 7F, or 0 if there is no such thread.
 */
struct r_a16_x16 TitleThreadFind(u16 a, u16 x)
{
    struct r_a16_x16 none = { 0, 0 };
    u8 number = LO(a);
    u16 thread;
    int i;

    (void)x;
    if (number == 0) {
        return none;
    }
    thread = rd16(title_threads);
    for (i = 0; i < THREADS; i++) {
        if (LO(rd16(THREAD_NUMBER + thread)) == number) {
            struct r_a16_x16 found = { number, thread };

            return found;
        }
        thread = (u16)(thread + THREAD_RECORD);
    }
    none.a = thread;
    return none;
}

/*
 * @routine E0:AD41 TitleThreadOwnDirectPage
 * WHAT IT DOES: Gives the running thread the page of its own stack as its direct page.
 * HOW: The original sets D to the stack pointer's page. In the C the callers hand the direct page on, so
 * nothing is left to do here.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleThreadOwnDirectPage(void)
{
}

/*
 * @routine E0:AD4B TitleThreadOwnMemory
 * WHAT IT DOES: Looks up the memory the running thread got when it was made.
 * HOW: Reads it from the record; the original has its address in X at the end. Nothing in the program calls
 * it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing that anybody uses.
 */
void TitleThreadOwnMemory(void)
{
    u16 thread = rd16(title_thread_running);

    (void)rd16(THREAD_MEMORY + thread);
}

/*
 * @routine E0:AD60 TitleThreadOwnTimer
 * WHAT IT DOES: Looks up the running thread's timer.
 * HOW: Reads it from the record; the original has its address in X at the end. Nothing in the program calls
 * it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing that anybody uses.
 */
void TitleThreadOwnTimer(void)
{
    u16 thread = rd16(title_thread_running);

    (void)rd16(THREAD_TIMER + thread);
}
