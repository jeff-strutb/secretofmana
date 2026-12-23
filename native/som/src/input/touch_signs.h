/* touch_signs.h: the few pictures of the touch controls that the game has none for, in dots like its own. */
#ifndef SOM_TOUCH_SIGNS_H
#define SOM_TOUCH_SIGNS_H

#include "pause/canvas.h"

typedef enum TouchSign {
    SIGN_NONE,
    SIGN_BOOT,                  /* running */
    SIGN_TALK, SIGN_LOOK, SIGN_SHOP,    /* a bubble: somebody who speaks, a chest or a thing, a shop or an inn */
    SIGN_NEXT,                  /* a text goes on */
    SIGN_CHOOSE,                /* what is marked in it is taken */
    TOUCH_SIGNS
} TouchSign;

/* With its middle there. Grey: it can do nothing now. */
void touch_sign(Canvas *c, TouchSign sign, int x, int y, bool grey);

/* A colour without its colour. */
u32 touch_grey(u32 colour);

#endif
