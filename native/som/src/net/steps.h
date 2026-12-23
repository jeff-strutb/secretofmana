/*
 * steps.h: the game run by several machines at once.
 *
 * Each runs all of it, step by step, and only what the players do goes over the network. Nobody waits for that: a step is run at once with what
 * is known, the others taken to go on as they did. When what they did arrives and was something else, the state from before that step is put back
 * and the steps since are run again, all within the same update. So a player's own hero answers at once, wherever the others are.
 *
 * The steps are numbered; the number is the same on every machine. What each does goes in one stream for each player and one for the seats,
 * which the host alone fills. net/session.c brings the streams from machine to machine.
 */
#ifndef SOM_NET_STEPS_H
#define SOM_NET_STEPS_H

#include "system/step.h"

enum { STREAM_SEATS = PLAYERS, STREAMS };
enum { STEPS_KEPT = 1024 };             /* of the last ones the streams are still there, for a machine that comes later */
enum { STEPS_AHEAD_MOST = 12 };         /* of what is known from everybody: then the game stands until something comes */

/* Begins with the state that stands, as before step `first`, on machine `own`. Ended, the present state stays. */
void steps_begin(int own, s32 first, const Seats *seats);
void steps_end(void);
bool steps_run(void);                   /* between the two */

/* ---- an update ---- */
void steps_put_present(void);
void steps_show(void);                  /* the state becomes this machine's picture of the present; steps_put_present() before anything else */
int steps_wait_for(void);               /* the player of another view whom it waits for, with an older picture; -1: nobody */           /* first of all: the state again, which the picture may have changed */
/* What came is taken in, the present step run by what this machine's players do: `count` times, by turns ahead of what is told. */
void steps_go(int count, const Telling own[PLAYERS]);
void steps_state_is_new(void);          /* the present state was put in place by somebody else: a quick save */

s32 steps_next(void);                   /* the number of the step that comes next */
s32 steps_certain(void);                /* all before this one were run with what the players really did */
const u8 *steps_certain_state(s32 *step);       /* the newest state that is certain (net/state.h), and the step it is before */
bool steps_stood(void);                 /* in the last update the game had to wait for another machine */

/* ---- the streams ---- */
s32 steps_known(int stream);            /* the first step it does not reach */
bool steps_telling(int player, s32 step, Telling *t);           /* false: not known, or no more */
bool steps_seats(s32 step, Seats *seats);
void steps_take_telling(int player, s32 step, const Telling *t);    /* what comes from others: only the next of a stream is taken */
void steps_take_seats(s32 step, const Seats *seats);
void steps_set_seats(const Seats *seats);       /* the host: from the next step on */
Seats steps_seats_wanted(void);
/* The host: a player's machine says nothing any more. What is missing of his stream is nothing, up to the present. */
void steps_fill(int player);

/* A number of the state before a certain step, to compare; false: it is not certain, or long ago. */
bool steps_print(s32 step, u32 *print);

#endif
