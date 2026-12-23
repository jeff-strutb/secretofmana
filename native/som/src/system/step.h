/*
 * step.h: one step of the game, a sixtieth of a second, by what its players do (input/told.h) and by who they are.
 *
 * It asks nothing of the machine it runs on: from the same state and with the same Turn it comes to the same state anywhere. So a step can be taken
 * back and run again, ahead of the picture and in a network game (net/steps.h).
 */
#ifndef SOM_STEP_H
#define SOM_STEP_H

#include "input/told.h"
#include "plus/plus.h"

/* Who is at each player's controls: a number for each machine of a network game, 0 the one whose game it is; and what that one has set for all. */
enum { MACHINES = PLAYERS, OWN_MACHINE = 0 };
typedef struct Seats {
    u8 machine[PLAYERS];
    u8 in_japanese;                     /* 1: the texts are to be in Japanese (language.h) */
    s16 view_x, view_y;                 /* the largest view of all of them (video/view.h), by which the game goes */
    u8 switches[PLUS_SWITCH_BYTES];     /* in a network game those of a "New Game +", as the host has them */
} Seats;
_Static_assert(sizeof(Seats) == 14, "nothing lies between its fields");

typedef struct Turn {
    Telling told[PLAYERS];
    Seats seats;
} Turn;

/* What happens in a step to the players of other machines: one who has come takes part as soon as he can, the hero of one who is gone goes by
   himself. False: the game leaves for a part that no network game goes into, and stands still before it (net/session.c). */
bool game_step(const Turn *turn, bool in_net_game);
bool game_stands(void);
int game_guide(void);                   /* the player who guides the ring, the menu or the choice that is open; -1: nobody has to */
bool game_in_net(void);                 /* the step that runs is one of a network game */
void game_go_on(void);                  /* it is taken out of the network game: that part begins with the next step */

void game_begin(void);                  /* once, with the first update */
void game_to_title(void);               /* wherever the running part is: nothing it left half done may reach into the title */
void game_follow_language(void);        /* at the title and the choice of a game, which begin again in the language that is wanted */
bool game_is_played(void);              /* a map, a flight: neither the title nor the choice of a saved game */
bool game_is_on_map(void);
bool game_ends_in_sky(void);            /* it stands before the end of the story, which everybody sees */

enum { RUN_AHEAD = 1 };         /* updates by which the game shows walking, a turning ring or a turn in flight late: docs/som/native/RUNAHEAD.md */

#endif
