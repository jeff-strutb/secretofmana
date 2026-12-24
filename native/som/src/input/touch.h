/*
 * touch.h: the first player's controls on a touch screen, over the game's picture.
 *
 * What is there goes by what the game does now (touch_offers.c). On a map: a stick, the weapon, running, the ring menu, the other heroes,
 * and a bubble over whoever can be talked to. A text goes on at a touch anywhere. In the ring menus and the menus that fill the screen the
 * finger is on the picture itself: it turns the ring, taps what it wants. A flight has a stick, and controls that rise and sink. The
 * console's own buttons are nowhere.
 *
 * A finger keeps what it landed on until it is lifted. From the weapon it may slide to what goes with that, with the weapon still held: to
 * the control that keeps the hero's facing, and in a "New Game +" to blocking. The stick is wherever a finger lands left of the middle, off
 * any control.
 */
#ifndef SOM_TOUCH_H
#define SOM_TOUCH_H

#include "input/controls.h"
#include "system/state.h"

struct nshvc_input;

typedef enum TouchPiece {
    TOUCH_PERSON,                       /* the bubble over whom the hero can talk to, and he himself */
    TOUCH_ACT,                          /* strikes and charges, talks, goes on with a text */
    TOUCH_BACK,                         /* out of a choice */
    TOUCH_RUN, TOUCH_KEEP_FACING,
    TOUCH_RING,                         /* the ring menu of the player's own hero */
    TOUCH_ALLY, TOUCH_OTHER_ALLY,       /* a tap: his ring menu; held: the player leads him */
    TOUCH_JOIN,
    TOUCH_NEXT_KIND, TOUCH_KIND_BEFORE, /* the ring after and before this one */
    TOUCH_ALL,                          /* a spell goes to all it can */
    TOUCH_DONE, TOUCH_ERASE,            /* a menu that fills the screen: what was set counts; the last letter goes */
    TOUCH_SWITCH,                       /* the other skills, the other map, the other view */
    TOUCH_RISE, TOUCH_SINK, TOUCH_MAP,  /* in a flight */
    TOUCH_SECOND, TOUCH_SET_SECOND,     /* "New Game +": to the hero's second weapon; the one at the top of the ring becomes that */
    TOUCH_STATUS,                       /* there too: from the skills to the status */
    TOUCH_QUICK, TOUCH_BAG, TOUCH_PANEL,        /* there too: the quick menu, in it the items, and what it has */
    TOUCH_BLOCK,                        /* there too: held, the hero blocks; the hero himself is the same */
    TOUCH_PAUSE, TOUCH_STICK, TOUCH_KNOB,
    TOUCH_PIECES
} TouchPiece;

/* From controls_read(), once an update. */
void touch_read(const struct nshvc_input *in);
u16 touch_held(void);                   /* BUTTON_ bits */
void touch_put_away(void);              /* another device is used: hidden until a finger lands */
bool touch_shown(void);                 /* the first player plays by touch: on a phone from the start, elsewhere once a finger has landed;
                                           no button is to be named or drawn then */

/* What landed in this update. */
bool touch_on_pause(void);
bool touch_landed(float *x, float *y);  /* anywhere, in window pixels: for the pause menu */

/* ---- for input/told.c, which tells the game ---- */

/* A finger on the game's picture, off every control. Places are in dots of the original's screen. */
typedef struct TouchFinger {
    u8 number;                          /* the next has another; 0: there was none yet */
    bool held;
    bool moved;                         /* further than a tap may; it stays so */
    int from_x, from_y;                 /* where it landed */
    int x, y;                           /* where it is, or was lifted */
} TouchFinger;
TouchFinger touch_finger(void);
bool touch_lifted(void);                /* it was lifted in this update */
u32 touch_landed_on(void);              /* a bit for each control the menus take that one has landed on in this update, */
void touch_landed_where(float *x, float *y);    /* and where on the last of them, from 0 to 1 */
/* What the touch screen asked for in this update that no button asks for: the ring of a certain hero, or to lead him. */
typedef struct TouchWish { int wish; Actor *hero; } TouchWish;      /* a Wish of engine/players.h */
bool touch_wish(TouchWish *w);          /* false: nothing */
void touch_wish_for(int wish, Actor *hero);     /* the same from the pause menu, for this update */

/* ---- between the files of the touch screen ---- */

/* A phone or tablet: the controls are there before anything has been touched. */
#if defined(__ANDROID__) || (defined(__APPLE__) && defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__))
enum { TOUCH_DEVICE = 1 };
#else
enum { TOUCH_DEVICE = 0 };
#endif

/* ---- touch_offers.c: what the game can be asked for now ---- */

typedef enum TouchScene {
    SCENE_NONE,                         /* the game goes by itself */
    SCENE_TITLE, SCENE_MAP, SCENE_EVENT, SCENE_FLIGHT, SCENE_WORLD,     /* the controls hold buttons */
    SCENE_RING, SCENE_MENU, SCENE_QUICK,        /* the menu takes what was touched: told.h */
    SCENES
} TouchScene;

typedef struct TouchOffers {
    TouchScene scene;
    u64 there;                          /* a bit for each piece */
    u64 ready;                          /* of those: what the game would do at once */
    Actor *hero;                        /* whom the player leads on a map, whose ring or status is shown, or NULL */
    Actor *ally[2];
    const Actor *person;                /* whom he can talk to, or NULL */
    bool asks;                          /* a text waits for a choice */
    const char *word[TOUCH_PIECES];     /* on a control that says something else from place to place; NULL: its usual word, if any */
    u16 back, other;                    /* the buttons for TOUCH_BACK and TOUCH_SWITCH here */
} TouchOffers;
TouchOffers touch_offers(void);         /* for the player of this machine */
TouchScene touch_scene(int player);     /* by the game's state alone, the same on every machine; players differ only in who has a quick menu open */
/* The heroes in play besides `shown`, a number: the first and the second of them, as TOUCH_ALLY and TOUCH_OTHER_ALLY show them; -1: none. */
int touch_other_hero(int shown, int which);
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
