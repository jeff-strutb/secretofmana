/*
 * view.h: how much more than the original's screen is seen. The game plays in 256 by 224 dots, and all its places on the
 * screen count from there; the view is a frame round them, as large as the window's shape asks for. In a window of 4:3 it
 * is nothing. A window narrower than 8:7 shows what one of 8:7 does, between bars.
 */
#ifndef SOM_VIEW_H
#define SOM_VIEW_H

#include "system/types.h"

enum { SCREEN_ACROSS = 256, SCREEN_DOWN = 224 };        /* the original's */
enum { NARROWEST_WIDE = 8, NARROWEST_HIGH = 7 };        /* the narrowest shape of the view */
enum { VIEW_X_MOST = 256, VIEW_Y_MOST = 18 };           /* the second is what the narrowest shape asks for */

/* Dots seen past the original's screen: on the left and as many on the right, above and as many below. */
typedef struct View {
    int x, y;
    float shape;                /* width by height the picture is shown at, the window's where it can be, which whole dots seldom fit; 0: that of the dots */
} View;
extern View view;

/* Fits it to the window: at the beginning of each update. */
void view_choose(void);

static inline bool view_is_larger(void) { return view.x != 0 || view.y != 0; }

/* Fields of 16 dots that the frame reaches into. */
static inline int view_fields_across(void) { return (view.x + 15) / 16; }
static inline int view_fields_down(void) { return (view.y + 15) / 16; }

/* A place across as one byte, for what tells left from right by it: one beside the original's screen counts as its edge. */
static inline u8 view_side_of(int x)
{
    if (view.x == 0)
        return (u8)x;
    return (u8)(x < 0 ? 0 : x > 255 ? 255 : x);
}

/* The side a sound comes from, in steps of 16 up to 240. It is never 0, which stands for no side, and beside the screen it is its edge. */
static inline u8 view_sound_side(int x)
{
    enum { LEFT = 0x10, RIGHT = 0xF0, MIDDLE = 128 };

    if (x < 0 || x > 255)
        return x < 0 ? LEFT : RIGHT;
    return (u8)((x & 0xF0) + (x < MIDDLE ? LEFT : 0));
}

/* A place that the original keeps as a byte, so that one past an edge begins at the other side; in a larger view it can be seen there. */
static inline int view_byte_across(int x) { return view.x == 0 ? (u8)x : x; }
static inline int view_byte_down(int y) { return view.y == 0 ? (u8)y : y; }

#endif
