/*
 * The title program's threads: whose turn it is, how they sleep and wake, their timers, and what they send each other.
 *
 * The original's threads each have a stack and are interrupted once a frame. Here a thread's routine returns when it goes
 * to sleep and is called again when it is woken; the order in which they have their turns is the original's.
 */
#include "title/program.h"

#include <assert.h>

static KEEP_HERE TitleThread threads[TITLE_THREADS];

/* Those that are over and still hold their places; the last one to end is the first to be buried. */
static KEEP_HERE TitleThread *ended[TITLE_THREADS];
static KEEP_HERE int ended_count;

static KEEP_HERE u32 wakings;        /* how often a thread was put among those that are awake */

/*
 * @routine E0:A826 TitleThreadInit
 * WHAT IT DOES: No thread is there.
 */
void TitleThreadInit(void)
{
    for (int i = 0; i < TITLE_THREADS; i++)
        threads[i] = (TitleThread){ .number = i };
    ended_count = 0;
    wakings = 0;
}

/*
 * @routine E0:A8D6 TitleThreadMakeReady
 * WHAT IT DOES: Puts a thread among those that are awake, behind the others of its priority.
 */
static void TitleThreadMakeReady(TitleThread *t)
{
    t->state = TITLE_AWAKE;
    t->awake_since = ++wakings;
}

/*
 * @routine E0:AC69 TitleThreadWake
 */
static void TitleThreadWake(TitleThread *t)
{
    if (t->state == TITLE_ASLEEP)
        TitleThreadMakeReady(t);
}

/*
 * @routine E0:AAFF TitleThreadMake
 * @routine E0:AA77 TitleThreadTakeStack
 * @routine E0:AB88 TitleThreadStart
 * WHAT IT DOES: Starts a thread in the first place that is free.
 */
TitleThread *TitleThreadStart(TitleThread *parent, const TitlePlan *plan)
{
    for (int i = 0; i < TITLE_THREADS; i++) {
        TitleThread *t = &threads[i];

        if (t->state == TITLE_FREE) {
            *t = (TitleThread){ .number = i, .parent = parent, .plan = plan };
            TitleThreadMakeReady(t);
            return t;
        }
    }
    return NULL;
}

/*
 * @routine E0:ACAC TitleThreadEnd
 * WHAT IT DOES: Has a thread go on with the routine for its end, from the start, when its turn comes.
 * HOW: One that is awake keeps its place among the others. Messages it has not read stay with it.
 */
void TitleThreadEnd(TitleThread *t)
{
    if (t == NULL || t->state == TITLE_FREE || t->state == TITLE_ENDED)
        return;
    TitleThreadWake(t);
    t->ending = true;
    t->in_wait = false;
    t->step = (Step){ 0 };
}

/* Puts a message behind the others a thread has, and wakes it. */
static void put_in_inbox(TitleThread *to, TitleMessage message)
{
    assert(to->waiting_messages < TITLE_INBOX);
    to->inbox[to->waiting_messages++] = message;
    TitleThreadWake(to);
}

/*
 * @routine E0:B1A9 TitleMessageTake
 * @routine E0:B258 TitleMessageSend
 */
void TitleMessageSend(TitleThread *from, TitleThread *to, TitleWord word)
{
    if (to != NULL && to->state != TITLE_FREE)
        put_in_inbox(to, (TitleMessage){ .kind = TITLE_MESSAGE, .word = word, .from = from });
}

void TitleButtonSend(TitleThread *to)
{
    if (to->state != TITLE_FREE)
        put_in_inbox(to, (TitleMessage){ .kind = TITLE_BUTTON });
}

/*
 * @routine E0:CCB7 TitleTimerCountEarly
 * @routine E0:CD05 TitleTimerCountRest
 * @routine E0:CC8C TitleTimerRunOut
 * WHAT IT DOES: Counts the timers down. That the time is up comes as a message like any other, behind those that are
 * there already.
 */
void TitleTimersCount(void)
{
    for (int i = 0; i < TITLE_THREADS; i++) {
        TitleThread *t = &threads[i];

        if (t->counting && --t->frames_left == 0) {
            t->counting = false;
            put_in_inbox(t, (TitleMessage){ .kind = TITLE_TIME_UP });
        }
    }
}

/*
 * @routine E0:A911 TitleThreadSwitch
 * WHAT IT DOES: A thread's wait begins. If it has a message, or only wants to let the others have their turn, it stays awake
 * and goes behind those of its priority.
 */
static Progress go_to_sleep(TitleThread *t, bool only_give_way)
{
    t->in_wait = true;
    if (only_give_way || t->waiting_messages > 0)
        TitleThreadMakeReady(t);
    else
        t->state = TITLE_ASLEEP;
    return WAITING;
}

/*
 * @routine E0:B20B TitleMessageUnlink
 * @routine E0:CC43 TitleTimerStop
 * WHAT IT DOES: A thread's wait is over: its timer stops, keeping what it had left, and the first message is taken off.
 */
static Progress wake_up(TitleThread *t)
{
    t->in_wait = false;
    t->counting = false;
    t->got = (TitleMessage){ .kind = TITLE_TIME_UP };
    if (t->waiting_messages > 0) {
        t->got = t->inbox[0];
        t->waiting_messages--;
        for (int i = 0; i < t->waiting_messages; i++)
            t->inbox[i] = t->inbox[i + 1];
    }
    return DONE;
}

/*
 * @routine E0:ABE7 TitleThreadWait
 * @routine E0:CC16 TitleTimerSet
 * @routine E0:AEC4 TitleWaitOrButton
 * WHAT IT DOES: Sleeps for a number of frames or until a message comes.
 */
Progress TitleThreadWait(TitleThread *t, int frames)
{
    if (t->in_wait)
        return wake_up(t);
    if (frames != 0) {
        t->frames_left = (u16)frames;
        t->counting = true;
    }
    return go_to_sleep(t, frames == 0);
}

/*
 * @routine E0:ABAD TitleThreadWaitMessage
 * @routine E0:CC57 TitleTimerResume
 * WHAT IT DOES: Sleeps for what the wait before had left, or until a message comes.
 */
Progress TitleThreadWaitRest(TitleThread *t)
{
    if (t->in_wait)
        return wake_up(t);
    t->counting = t->frames_left != 0;
    return go_to_sleep(t, false);
}

/*
 * @routine E0:B2FB TitleMessageWait
 */
Progress TitleMessageWait(TitleThread *t)
{
    if (t->in_wait)
        return wake_up(t);
    return go_to_sleep(t, false);
}

/*
 * @routine E0:AA22 TitleThreadFinished
 */
static void TitleThreadFinished(TitleThread *t)
{
    t->state = TITLE_ENDED;
    t->counting = false;
    ended[ended_count++] = t;
}

/*
 * @routine E0:A9C7 TitleThreadBury
 * @routine E0:AAD7 TitleThreadGiveRecord
 * WHAT IT DOES: Frees the place of one thread that is over.
 * HOW: One a frame, as in the original: until then the place counts as used, and the intro may find none for a flyer.
 */
void TitleThreadBury(void)
{
    if (ended_count > 0)
        ended[--ended_count]->state = TITLE_FREE;
}

/* The thread whose turn is next: the lowest priority number, and of equals the one that has been awake longest. */
static TitleThread *next_awake(void)
{
    TitleThread *next = NULL;

    for (int i = 0; i < TITLE_THREADS; i++) {
        TitleThread *t = &threads[i];

        if (t->state != TITLE_AWAKE)
            continue;
        if (next == NULL || t->plan->priority < next->plan->priority
            || (t->plan->priority == next->plan->priority && t->awake_since < next->awake_since))
            next = t;
    }
    return next;
}

/*
 * @routine E0:A961 TitleThreadGoOn
 * WHAT IT DOES: A thread's turn: its routine goes on until it sleeps or is over.
 */
static void TitleThreadGoOn(TitleThread *t)
{
    TitleRoutine routine = t->ending ? t->plan->end : t->plan->run;

    if (routine == NULL || routine(t) == DONE)
        TitleThreadFinished(t);
    else
        assert(t->in_wait);     /* only the waits of this file may return WAITING */
}

/*
 * @routine E0:A88F TitleThreadRunAll
 * @routine E0:A948 TitleThreadRunNext
 * @routine E0:A8BE TitleThreadLast
 * WHAT IT DOES: One frame of all threads. The original has a last thread that only looks whether the others are over.
 */
bool TitleThreadRunAll(void)
{
    TitleThread *t;

    while ((t = next_awake()) != NULL)
        TitleThreadGoOn(t);
    for (int i = 0; i < TITLE_THREADS; i++)
        if (threads[i].state == TITLE_ASLEEP)
            return true;
    return false;
}
