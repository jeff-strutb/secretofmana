/*
 * told.h: what the players do, as the game hears of it: once in each step, all of it at once.
 *
 * The devices are read in the real update (controls.h, touch.h, typing.h). What comes of that is put together here for each player, and the
 * game asks nobody else. So a step is the same wherever it is run with the same tellings: in a step ahead, and in a network game on every
 * machine (net/steps.h).
 */
#ifndef SOM_TOLD_H
#define SOM_TOLD_H

#include "input/touch.h"

/* Bits of Telling.flags. */
enum {
    TOLD_THERE = 0x01,                  /* he has controls */
    TOLD_CAN_SET = 0x02,                /* and can see and change them: controls_can_be_set() */
    TOLD_RETURNS = 0x04,                /* controls_direction_returns() */
    TOLD_BY_TOUCH = 0x08,               /* he plays on the glass: no button is to be named or drawn */
    TOLD_BY_KEYBOARD = 0x10,
    TOLD_FINGER = 0x20,                 /* a finger is on the picture, */
    TOLD_FINGER_MOVED = 0x40,           /* and further from where it landed than a tap may be */
    TOLD_LIFTED = 0x80                  /* it was lifted in this step */
};

/* What one player does in one step. It goes over the network as it stands, field by field. */
typedef struct Telling {
    u16 held;                           /* BUTTON_ bits */
    u8 flags;
    u8 finger;                          /* counts the fingers that have landed on the picture, round after 255; 0: none yet */
    s16 from_x, from_y, x, y;           /* that finger: where it landed, where it is or was lifted; dots of the original's screen */
    u32 landed;                         /* a bit for each TouchPiece that a finger has landed on in this step */
    u8 wish, wish_hero;                 /* a Wish and the hero's number, each and one; 0: none */
    u8 typed;                           /* a letter, TYPED_ERASE or TYPED_DONE; 0: none */
    u8 on_x, on_y;                      /* where on the last control that a finger has landed on: 0 to 255 */
    u8 spare[3];                        /* 0 */
} Telling;

/* What this machine's own controls say now for one of its players, 0 to 2. The touch screen and the letters are the first one's. `next`: a letter
   that has been typed is taken from those that wait. */
Telling telling_of_controls(int player, bool next);
/* The same held on: what happens once is left out. */
Telling telling_held(Telling t);
bool telling_same(const Telling *one, const Telling *other);

/* Before each step of the game: what all players do in it. */
void told_step(const Telling all[PLAYERS]);

/* ---- for the game ---- */

u16 told_held(int player);
bool told_flag(int player, u8 flag);            /* TOLD_ bits */
bool told_key(int player, char *key);           /* 'A' to 'Z', '0' to '9', a space, TYPED_ERASE or TYPED_DONE: once */

/* What a finger does off every control. What has happened is told once, and forgotten when nobody asks for half a second or the game does
   something else. */
TouchFinger told_finger(int player);
bool told_lift(int player, TouchFinger *f);     /* it was lifted */
bool told_tap(int player, int *x, int *y);      /* the same, if it had not moved; a finger that had is forgotten too */
bool told_piece(int player, TouchPiece piece);  /* one landed on this control, */
bool told_piece_on(int player, TouchPiece piece, float *x, float *y);   /* and where on it, from 0 to 1 */

/* ---- whose machine this is ---- */

/* The player of this machine's first controls, whom its touch screen, its pause menu and its picture serve: 0 but in a network game. */
int player_here(void);
void player_here_set(int player);

#endif
