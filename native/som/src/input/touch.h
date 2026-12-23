/*
 * touch.h: the first player's controls on a touch screen, over the game's picture.
 *
 * What is there goes by what the game does now (touch_offers.c). On a map: a stick, the weapon, running, the ring menu, the other heroes,
 * and a bubble over whoever can be talked to. While an event speaks: going on, and going back. Everywhere else, and always when the player
 * has chosen that (system/settings.h), the console's own buttons.
 *
 * A finger that lands left of the middle, off any control, is the stick, whose middle goes where it landed. A finger keeps what it landed on
 * until it is lifted, but for two: on the console's four buttons it may slide from one to the next, and from the weapon up to the control
 * that keeps the hero's facing, with the weapon still held.
 */
#ifndef SOM_TOUCH_H
#define SOM_TOUCH_H

#include "input/controls.h"
#include "system/state.h"

struct nshvc_input;

/* From controls_read(), once an update. */
void touch_read(const struct nshvc_input *in);
u16 touch_held(void);                   /* BUTTON_ bits */
void touch_put_away(void);              /* another device is used: hidden until a finger lands */
bool touch_shown(void);                 /* the first player plays by touch: on a phone from the start, elsewhere once a finger has landed */

/* What landed in this update. */
bool touch_on_pause(void);
bool touch_landed(float *x, float *y);  /* anywhere, in window pixels: for the pause menu */

/* ---- between the files of the touch screen ---- */

/* A phone or tablet: the controls are there before anything has been touched. */
#if defined(__ANDROID__) || (defined(__APPLE__) && defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__))
enum { TOUCH_DEVICE = 1 };
#else
enum { TOUCH_DEVICE = 0 };
#endif

typedef enum TouchPiece {
    TOUCH_A, TOUCH_B, TOUCH_X, TOUCH_Y, TOUCH_L, TOUCH_R, TOUCH_SELECT, TOUCH_START,    /* the console's */
    TOUCH_PERSON,                       /* the bubble over whom the hero can talk to, and he himself */
    TOUCH_ACT,                          /* strikes and charges, talks, goes on with a text */
    TOUCH_BACK,                         /* out of a choice */
    TOUCH_RUN, TOUCH_KEEP_FACING,
    TOUCH_RING,                         /* the ring menu of the player's own hero */
    TOUCH_ALLY, TOUCH_OTHER_ALLY,       /* a tap: his ring menu; held: the player leads him */
    TOUCH_JOIN,
    TOUCH_PAUSE, TOUCH_STICK, TOUCH_KNOB,
    TOUCH_PIECES
} TouchPiece;

/* ---- touch_offers.c: what the game can be asked for now ---- */

typedef struct TouchOffers {
    u32 there;                          /* a bit for each piece */
    u32 ready;                          /* of those: what the game would do at once */
    Actor *hero;                        /* whom the player leads on a map, or NULL */
    Actor *ally[2];
    const Actor *person;                /* whom he can talk to, or NULL */
    bool asks;                          /* a text waits for a choice */
    bool on_map;                        /* the map's own controls, not those of an event or the console's */
} TouchOffers;
TouchOffers touch_offers(void);
static inline bool touch_offered(const TouchOffers *o, TouchPiece piece) { return o->there >> piece & 1; }
static inline bool touch_ready(const TouchOffers *o, TouchPiece piece) { return o->ready >> piece & 1; }

/* ---- touch_places.c: where everything is ---- */

/* The middle and half of the width and height, in window pixels. */
typedef struct TouchPlace { float x, y, w, h; } TouchPlace;
typedef struct TouchLayout {
    TouchPlace piece[TOUCH_PIECES];
    float point;                        /* a 375th of the screen's shorter side */
    int across, down;                   /* a dot of the controls' pictures, in window pixels: the shape of the game's own, whole pixels */
} TouchLayout;
enum { STICK_HALF = 60 };               /* points */
TouchLayout touch_layout(const TouchOffers *o);
/* The size of a piece's picture in dots; the stick's go by touch_layout(). */
typedef struct TouchSize { int w, h; } TouchSize;
TouchSize touch_size(TouchPiece piece);

/* ---- touch.c ---- */

bool touch_presses(TouchPiece piece);
int touch_holds(TouchPiece piece);      /* for so many updates now, 0 when no finger is on it */
bool touch_steers(float *middle_x, float *middle_y, float *lean_x, float *lean_y);  /* the stick is held; its middle in pixels, the lean in points */

/* ---- touch_draw.c ---- */

void touch_draw(bool hidden);           /* in every picture, under the pause menu */

#endif
