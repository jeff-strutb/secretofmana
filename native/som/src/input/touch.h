/*
 * touch.h: the first player's controls on a touch screen, over the game's picture: a stick at the lower left, the four buttons at the lower
 * right in the places they have on the console's pad, L and R above them, Select, Start and the pause button in the upper corners.
 *
 * A finger that lands left of the middle, off any button, is the stick, whose middle goes where it landed. One on the four buttons may
 * slide from one to the next. The places and sizes are for the shape of the screen and what of it is free (touch_layout).
 */
#ifndef SOM_TOUCH_H
#define SOM_TOUCH_H

#include "input/controls.h"
#include "system/types.h"

struct nshvc_input;

/* From controls_read(), once an update. */
void touch_read(const struct nshvc_input *in);
u16 touch_held(void);                   /* BUTTON_ bits */
void touch_put_away(void);              /* another device is used: hidden until a finger lands */
bool touch_shown(void);                 /* the first player plays by touch: on a phone from the start, elsewhere once a finger has landed */

/* What landed in this update. */
bool touch_on_pause(void);
bool touch_landed(float *x, float *y);  /* anywhere, in window pixels: for the pause menu */

/* ---- for the picture (touch_draw.c) ---- */

typedef enum TouchPiece {
    TOUCH_A, TOUCH_B, TOUCH_X, TOUCH_Y, TOUCH_L, TOUCH_R, TOUCH_SELECT, TOUCH_START, TOUCH_PAUSE, TOUCH_STICK, TOUCH_KNOB,
    TOUCH_PIECES
} TouchPiece;

/* The middle and half of the width and height, in window pixels. */
typedef struct TouchPlace { float x, y, w, h; } TouchPlace;
typedef struct TouchLayout { TouchPlace piece[TOUCH_PIECES]; float point; } TouchLayout;
TouchLayout touch_layout(void);
bool touch_presses(TouchPiece piece);

void touch_draw(bool hidden);           /* in every picture, under the pause menu */

#endif
