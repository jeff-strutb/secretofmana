/*
 * view.h: how much more than the original's screen is seen. The game plays in 256 by 224 dots, and all its places on the
 * screen count from there; the view is a frame round them, as large as the window's shape asks for. In a window of 4:3 it
 * is nothing.
 */
#ifndef SOM_VIEW_H
#define SOM_VIEW_H

#include "system/types.h"

enum { SCREEN_ACROSS = 256, SCREEN_DOWN = 224 };        /* the original's */
enum { VIEW_X_MOST = 256, VIEW_Y_MOST = 224 };

/* Dots seen past the original's screen: on the left and as many on the right, above and as many below. */
typedef struct View {
    int x, y;
    int foot;                   /* so far below its place on the original's screen the line with the heroes' points stands: at the foot of the
                                   view, but over what the screen has there of its own */
    float shape;                /* width by height of the window, which whole dots seldom fit; 0: that of the dots */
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

/* A place that the original keeps as a byte, so that one past an edge begins at the other side; in a larger view it can be seen there. */
static inline int view_byte_across(int x) { return view.x == 0 ? (u8)x : x; }
static inline int view_byte_down(int y) { return view.y == 0 ? (u8)y : y; }

#endif
