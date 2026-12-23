/*
 * session.h: a game over the local network: who hosts it, who is in it, and how it goes from one machine to the others.
 *
 * Anybody who plays with company can let others in (the pause menu), and they come and go while he plays: a machine that joins gets the state
 * of the running game and then runs it as he does (net/steps.h). The others talk to the host alone, who passes on what each does. Nothing that is
 * sent is waited for: whatever was not heard of is sent again.
 */
#ifndef SOM_NET_SESSION_H
#define SOM_NET_SESSION_H

#include "net/search.h"

typedef enum SessionState {
    SESSION_OFF,
    SESSION_HOSTS,
    SESSION_SEARCHES,
    SESSION_JOINS,                      /* it has asked to be let in */
    SESSION_TAKES,                      /* the game is on its way */
    SESSION_WAITS,                      /* the host has left his game, as for the title, and stays there for the others */
    SESSION_PLAYS
} SessionState;

/* Why the last one ended, or why a game cannot be joined. */
typedef enum SessionWhy {
    WHY_NOTHING, WHY_FULL,
    WHY_OTHER_GAME,                     /* another version of the program */
    WHY_CLOSED,                         /* the host has ended it */
    WHY_LOST,                           /* nothing is heard of him */
    WHY_NO_NETWORK,
    WHY_APART                           /* the machines did not play the same game, again and again */
} SessionWhy;

void session_open(void);                /* once, when the program starts */

/* ---- for the menus ---- */
SessionState session_state(void);
SessionWhy session_why(void);
bool session_is_guest(void);            /* the game that is shown is another machine's */
int session_percent(void);              /* SESSION_TAKES: how much of the game has come */
bool session_can_host(void);            /* there is more than one hero */
bool session_host(bool on);             /* false: there is no network */
bool session_search(void);              /* false: there is no network */
void session_join(const FoundGame *game);
void session_leave(void);               /* and the others are told. A guest is back at the title */
void session_game_is_other(void);       /* the host has put another game in place of the one that runs: a quick save */
void session_switch(int number, bool on);        /* one of a "New Game +" (plus/plus.h): for all who play, and not for a guest to set */
int session_guests(void);               /* how many machines are in the hosted game */
bool session_seat_is_far(int player);   /* another machine's player has it */
int session_machine_of(int player);

/* ---- an update, for system/main.c ---- */
void session_update(void);              /* takes what has come, before anything is run */
/* With a game that several run: its steps of this update. */
void session_run(const Telling controls[PLAYERS]);
bool session_holds_game(void);          /* this machine waits for the host's game, and has none to run */

#endif
