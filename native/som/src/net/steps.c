/* steps.c: see steps.h. */
#include "net/steps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine/views.h"
#include "net/net_sound.h"
#include "net/state.h"
#include "video/video.h"

enum { NONE = -1, COPIES = STEPS_AHEAD_MOST + 2 };

typedef struct Copy { s32 step; u8 *state; } Copy;

static bool on;
static int own;
static s32 present;
static s32 wrong;                       /* the first step that was run with something else than what was done; NONE */
static bool stood;

static Telling tellings[STEPS_KEPT][PLAYERS];
static Seats seats[STEPS_KEPT];
static s32 known[STREAMS];
static Turn used[STEPS_KEPT];           /* what each step was run with */
static Seats seats_wanted;

static Copy copies[COPIES];
static u32 prints[STEPS_KEPT];
static s32 print_steps[STEPS_KEPT];

/* ---- the streams ---- */

s32 steps_known(int stream) { return known[stream]; }
s32 steps_next(void) { return present; }
bool steps_run(void) { return on; }
bool steps_stood(void) { return stood; }

static bool is_kept(int stream, s32 step) { return step >= 0 && step < known[stream] && step >= known[stream] - STEPS_KEPT / 2; }

bool steps_telling(int player, s32 step, Telling *t)
{
    if (!is_kept(player, step))
        return false;
    *t = tellings[step % STEPS_KEPT][player];
    return true;
}

bool steps_seats(s32 step, Seats *s)
{
    if (!is_kept(STREAM_SEATS, step))
        return false;
    *s = seats[step % STEPS_KEPT];
    return true;
}

static void was_wrong(s32 step)
{
    if (step < present && (wrong == NONE || step < wrong))
        wrong = step;
}

void steps_take_telling(int player, s32 step, const Telling *t)
{
    if (!on || step != known[player] || step >= present + STEPS_KEPT / 2)
        return;
    tellings[step % STEPS_KEPT][player] = *t;
    known[player]++;
    if (step < present && !telling_same(&used[step % STEPS_KEPT].told[player], t))
        was_wrong(step);
}

void steps_take_seats(s32 step, const Seats *s)
{
    if (!on || step != known[STREAM_SEATS] || step >= present + STEPS_KEPT / 2)
        return;
    seats[step % STEPS_KEPT] = *s;
    known[STREAM_SEATS]++;
    if (step < present && memcmp(&used[step % STEPS_KEPT].seats, s, sizeof *s) != 0)
        was_wrong(step);
}

void steps_set_seats(const Seats *s) { seats_wanted = *s; }
Seats steps_seats_wanted(void) { return seats_wanted; }

/* As far as nobody has said anything else, who sits where stays as it is. */
static const Seats *seats_at(s32 step)
{
    return &seats[(step < known[STREAM_SEATS] ? step : known[STREAM_SEATS] - 1) % STEPS_KEPT];
}

static const Telling away;                              /* nobody has these controls, */
static const Telling still = { .flags = TOLD_THERE };   /* or somebody who does nothing with them */

/* A player whose telling has not come goes on with what he did; when it was another machine's until then, he has not begun. */
static Telling telling_at(int player, s32 step)
{
    if (step < known[player])
        return tellings[step % STEPS_KEPT][player];
    if (known[player] <= 0)
        return away;
    if (seats_at(step)->machine[player] != seats_at(known[player] - 1)->machine[player])
        return still;
    return telling_held(tellings[(known[player] - 1) % STEPS_KEPT][player]);
}

/* This machine's own players: up to the present, the step that is about to be run among it. Where he was given the seat for steps that have
   already been run here, he did nothing in them. The host's word on the seats comes later than the steps, but he does not take one from
   somebody who still plays: until then a seat stays whose it was. */
static void tell_own(const Telling *now)
{
    if (own == OWN_MACHINE)
        steps_take_seats(present, &seats_wanted);
    for (int player = 0; player < PLAYERS; player++)
        while (known[player] <= present && seats_at(known[player])->machine[player] == own)
            steps_take_telling(player, known[player], known[player] == present ? &now[player] : &still);
}

void steps_fill(int player)
{
    while (known[player] < present)
        steps_take_telling(player, known[player], &away);
}

s32 steps_certain(void)
{
    s32 certain = present;

    for (int stream = 0; stream < STREAMS; stream++)
        if (known[stream] < certain)
            certain = known[stream];
    return certain;
}

/* ---- the copies ---- */

static void note_print(s32 step)
{
    prints[step % STEPS_KEPT] = state_print();
    print_steps[step % STEPS_KEPT] = step;
}

/* The newest copy from before anything that can still change; NULL: there is none. */
static Copy *certain_copy(void)
{
    const s32 certain = steps_certain();
    Copy *newest = NULL;

    for (int i = 0; i < COPIES; i++)
        if (copies[i].step != NONE && copies[i].step <= certain && (newest == NULL || copies[i].step > newest->step))
            newest = &copies[i];
    return newest;
}

/* Of the present state, in the place of the oldest copy, but never of the one to go back to if the next thing that comes was unforeseen. */
static void copy_present(s32 step)
{
    const Copy *keep = certain_copy();
    Copy *to = NULL;

    for (int i = 0; i < COPIES && (to == NULL || to->step != step); i++)
        if (copies[i].step == step || (&copies[i] != keep && (to == NULL || copies[i].step < to->step)))
            to = &copies[i];
    state_take(to->state);
    to->step = step;
    note_print(step);
}

/* The state as it was before a step, or before the last one that there is a copy of. */
static s32 go_back(s32 step)
{
    const Copy *copy = NULL;

    for (int i = 0; i < COPIES; i++)
        if (copies[i].step != NONE && copies[i].step <= step && (copy == NULL || copies[i].step > copy->step))
            copy = &copies[i];
    if (copy == NULL) {
        fprintf(stderr, "net: there is no copy of the state before step %d\n", (int)step);
        abort();
    }
    state_put(copy->state);
    return copy->step;
}

const u8 *steps_certain_state(s32 *step)
{
    const Copy *copy = certain_copy();

    *step = copy->step;
    return copy->state;
}

bool steps_print(s32 step, u32 *print)
{
    if (step < 0 || step > steps_certain() || wrong != NONE || print_steps[step % STEPS_KEPT] != step)
        return false;
    *print = prints[step % STEPS_KEPT];
    return true;
}

/* ---- the steps ---- */

static void run_step(s32 step)
{
    Turn *turn = &used[step % STEPS_KEPT];

    turn->seats = *seats_at(step);
    for (int player = 0; player < PLAYERS; player++)
        turn->told[player] = telling_at(player, step);
    net_sound_step(step);
    game_step(turn, true);
}

/* From the first wrong step to the present. Of the copies only that at the last certain place is needed again, and the present one. */
static void run_again(s32 from)
{
    const s32 certain = steps_certain();

    from = go_back(from);
    for (int i = 0; i < COPIES; i++)
        if (copies[i].step > from)
            copies[i].step = NONE;
    for (s32 step = from; step < present; step++) {
        if (step != from) {
            if (step == certain)
                copy_present(step);
            else
                note_print(step);
        }
        run_step(step);
    }
    copy_present(present);
}

void steps_put_present(void)
{
    go_back(present);
    ViewsTakenBack();
}

/* What this machine showed last, while each has a picture of its own. */
static u8 *seen;
static bool is_seen;
static int waits_for = NONE;

void steps_show(void)
{
    waits_for = NONE;
    switch (ViewsShow(own)) {
    case VIEW_IS_THERE:
        is_seen = false;
        break;
    case VIEW_MADE:
        state_take(seen);
        is_seen = true;
        break;
    case VIEW_WAITS:
        waits_for = game_guide();
        if (is_seen)
            state_put(seen);
        break;
    }
}

int steps_wait_for(void) { return waits_for; }

void steps_go(int count, const Telling now[PLAYERS])
{
    if (wrong != NONE)
        run_again(wrong);
    wrong = NONE;
    stood = false;
    for (int i = 0; i < count; i++) {
        tell_own(now);
        if (wrong != NONE)                      /* a seat was given here, later than it counts */
            run_again(wrong);
        wrong = NONE;
        if (present - steps_certain() >= STEPS_AHEAD_MOST) {
            stood = true;
            break;
        }
        run_step(present);
        present++;
        copy_present(present);
    }
    net_sound_tell(present, steps_certain());
}

/* ---- the beginning and the end ---- */

static void forget_all(s32 first, const Seats *s)
{
    present = first;
    wrong = NONE;
    stood = false;
    seats_wanted = *s;
    for (int i = 0; i < COPIES; i++)
        copies[i].step = NONE;
    for (int i = 0; i < STEPS_KEPT; i++)
        print_steps[i] = NONE;
    for (int i = 0; i < STREAMS; i++)
        known[i] = first;
    if (first > 0) {                            /* what they did before is what they are taken to go on with */
        seats[(first - 1) % STEPS_KEPT] = *s;
        memset(tellings[(first - 1) % STEPS_KEPT], 0, sizeof tellings[0]);
    }
    net_sound_begin(first);
    copy_present(first);
}

void steps_begin(int machine, s32 first, const Seats *s)
{
    if (!on) {
        seen = malloc(state_bytes());
        if (seen == NULL)
            exit(EXIT_FAILURE);
    }
    if (!on)
        for (int i = 0; i < COPIES; i++) {
            copies[i].state = malloc(state_bytes());
            if (copies[i].state == NULL)
                exit(EXIT_FAILURE);
        }
    on = true;
    is_seen = false;
    own = machine;
    video_quiet(true);
    forget_all(first, s);
}

void steps_state_is_new(void)
{
    Seats s = seats_wanted;

    forget_all(present + 1, &s);
}

void steps_end(void)
{
    if (!on)
        return;
    go_back(present);
    on = false;
    waits_for = NONE;
    free(seen);
    seen = NULL;
    net_sound_end();
    for (int i = 0; i < COPIES; i++) {
        free(copies[i].state);
        copies[i].state = NULL;
    }
    video_show_new();
    video_quiet(false);
}
