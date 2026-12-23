/* touch.c: fingers as the first player's buttons, and as what no button asks for. */
#include "input/touch.h"

#include <math.h>

#include "engine/pads.h"
#include "engine/players.h"
#include "nshvc/nshvc.h"
#include "pause/canvas.h"

enum { FINGERS = 10 };

/* What a finger does from where it landed until it is lifted. */
typedef enum Role {
    ROLE_NONE, ROLE_STICK, ROLE_ONE,
    ROLE_GOES_ON,                       /* anywhere: a text goes on, the title is left */
    ROLE_PICTURE                        /* on what the picture shows */
} Role;
typedef struct Finger {
    s32 id;
    bool down;
    Role role;
    TouchPiece piece;                   /* that it holds; TOUCH_PIECES: none */
    TouchScene scene;                   /* in which it landed: in another one its control holds nothing */
    bool asked;                         /* a text waited for a choice then */
    u16 other;                          /* what TOUCH_SWITCH stood for then: it asks for the way back at once */
    u16 held;                           /* the buttons that comes to */
    int updates;                        /* since it landed */
    Actor *hero;                        /* whose portrait it is on; NULL once that has done something */
} Finger;

static KEEP_HERE Finger fingers[FINGERS];
static KEEP_HERE bool shown = TOUCH_DEVICE;
static KEEP_HERE bool on_pause, landed;
static KEEP_HERE float landed_x, landed_y;
static KEEP_HERE float stick_x, stick_y;     /* its middle, and how far the finger is from that, in points */
static KEEP_HERE float lean_x, lean_y;
static KEEP_HERE u16 held;

static KEEP_HERE TouchFinger on_picture;
static KEEP_HERE float picture_x, picture_y;    /* where that one landed, in window pixels */
static KEEP_HERE u8 lift_waits;                 /* so many updates more, as the next */
static KEEP_HERE u8 piece_waits[TOUCH_PIECES];
static KEEP_HERE int place_before;
static KEEP_HERE int width_before, height_before;   /* the window's */

/* ---- what the menus take ---- */

TouchFinger touch_finger(void) { return on_picture; }

bool touch_take_lift(TouchFinger *f)
{
    if (lift_waits == 0)
        return false;
    lift_waits = 0;
    *f = on_picture;
    return true;
}

bool touch_take_tap(int *x, int *y)
{
    TouchFinger f;

    if (!touch_take_lift(&f) || f.moved)
        return false;
    *x = f.x;
    *y = f.y;
    return true;
}

bool touch_take(TouchPiece piece)
{
    bool landed_on_it = piece_waits[piece] != 0;

    piece_waits[piece] = 0;
    return landed_on_it;
}

/* What nobody has taken is forgotten in time, or at once in another menu. */
static void let_wait(const TouchOffers *o)
{
    const int place = o->scene == SCENE_MENU ? SCENE_MENU + 1 + g.menu_screen : (int)o->scene;

    for (int i = 0; i < TOUCH_PIECES; i++)
        piece_waits[i] = place != place_before || piece_waits[i] == 0 ? 0 : piece_waits[i] - 1;
    lift_waits = place != place_before || lift_waits == 0 ? 0 : lift_waits - 1;
    place_before = place;
}

/* ---- what a finger holds ---- */

static const Finger *finger_as(Role role)
{
    for (int i = 0; i < FINGERS; i++)
        if (fingers[i].down && fingers[i].role == role)
            return &fingers[i];
    return NULL;
}

bool touch_steers(float *middle_x, float *middle_y, float *over_x, float *over_y)
{
    if (finger_as(ROLE_STICK) == NULL)
        return false;
    *middle_x = stick_x;
    *middle_y = stick_y;
    *over_x = lean_x;
    *over_y = lean_y;
    return true;
}

int touch_holds(TouchPiece piece)
{
    int longest = 0;

    for (int i = 0; i < FINGERS; i++)
        if (fingers[i].down && fingers[i].piece == piece && fingers[i].updates > longest)
            longest = fingers[i].updates;
    return longest;
}

bool touch_presses(TouchPiece piece)
{
    if (piece == TOUCH_STICK || piece == TOUCH_KNOB)
        return finger_as(ROLE_STICK) != NULL;
    if (piece == TOUCH_KEEP_FACING)
        return (held & pad_button_for(0, BUTTON_L)) != 0;
    return touch_holds(piece) > 0;
}

/* Each does what it says, wherever the player has put that in the game's own controller screen. */
static u16 button_of(const TouchOffers *o, TouchPiece piece)
{
    static const u16 buttons[TOUCH_PIECES] = {
        [TOUCH_PERSON] = BUTTON_B, [TOUCH_ACT] = BUTTON_B,
        [TOUCH_RUN] = BUTTON_A, [TOUCH_KEEP_FACING] = BUTTON_L, [TOUCH_JOIN] = BUTTON_START, [TOUCH_RISE] = BUTTON_A, [TOUCH_SINK] = BUTTON_B,
        [TOUCH_MAP] = BUTTON_START
    };
    const u16 button = piece == TOUCH_BACK ? o->back : piece == TOUCH_SWITCH ? o->other : piece < TOUCH_PIECES ? buttons[piece] : 0;

    if (button == 0 || o->scene == SCENE_RING || o->scene == SCENE_MENU)
        return 0;
    return pad_button_for(0, button);
}

/* A choice that comes up under a finger is not made by it. */
static u16 button_to_go_on(const TouchOffers *o)
{
    if (o->scene == SCENE_TITLE)
        return BUTTON_START;
    return o->scene == SCENE_EVENT && !o->asks ? pad_button_for(0, BUTTON_B) : 0;
}

/* ---- where a finger is ---- */

/* How far a place is outside of a piece, in points; 0 on it. */
static float outside(const TouchLayout *l, TouchPiece piece, float x, float y)
{
    const TouchPlace *at = &l->piece[piece];

    return hypotf(fmaxf(fabsf(x - at->x) - at->w, 0), fmaxf(fabsf(y - at->y) - at->h, 0)) / l->point;
}

/* The nearest of the pieces that are there; a little round each counts too. */
static TouchPiece piece_at(const TouchOffers *o, const TouchLayout *l, float x, float y)
{
    enum { ROUND = 10 };
    TouchPiece nearest = TOUCH_PIECES;
    float least = ROUND;

    for (TouchPiece piece = 0; piece < TOUCH_STICK; piece++) {
        float away = outside(l, piece, x, y);

        if (touch_offered(o, piece) && away < least) {
            least = away;
            nearest = piece;
        }
    }
    return nearest;
}

/* The bubble's own place and that of him below it. */
static bool on_person(const TouchOffers *o, const TouchLayout *l, float x, float y)
{
    enum { HIGH = 40, HALF_WIDE = 28 };         /* points */
    const TouchPlace *bubble = &l->piece[TOUCH_PERSON];

    return touch_offered(o, TOUCH_PERSON) && fabsf(x - bubble->x) < HALF_WIDE * l->point && y > bubble->y
        && y < bubble->y + bubble->h + HIGH * l->point;
}

/* ---- the stick ---- */

/* The middle goes where the finger lands, but no further out than where the stick can be seen whole. */
static void put_stick(const TouchLayout *l, float x, float y)
{
    const nshvc_display d = nshvc_display_info();
    const float half = STICK_HALF * l->point;

    stick_x = fmaxf(x, d.safe_left + half);
    stick_y = fminf(y, (float)d.height - d.safe_bottom - half);
}

/* How far the finger is from the middle, no further than the stick goes; past that the middle comes along. */
static void lean(float x, float y, float point)
{
    float away;

    lean_x = (x - stick_x) / point;
    lean_y = (y - stick_y) / point;
    away = hypotf(lean_x, lean_y);
    if (away <= STICK_HALF)
        return;
    lean_x *= STICK_HALF / away;
    lean_y *= STICK_HALF / away;
    if (away > STICK_HALF * 1.5f) {
        stick_x = x - lean_x * 1.5f * point;
        stick_y = y - lean_y * 1.5f * point;
    }
}

/* One of the two axes takes part: from 22.5 degrees off the other on, and 5 degrees more or less, so that a thumb on the edge between two
   of the eight ways does not flicker. */
static bool takes_part(float own, float other, bool before)
{
    const float begins = 0.5206f, ends = 0.3153f;       /* the tangents of 27.5 and 17.5 degrees */

    return own > other * (before ? ends : begins);
}

static u16 stick_directions(u16 before)
{
    enum { BEGINS = 14, ENDS = 10 };                    /* points from the middle */
    const float x = fabsf(lean_x), y = fabsf(lean_y);
    const u16 across = lean_x < 0 ? BUTTON_LEFT : BUTTON_RIGHT, down = lean_y < 0 ? BUTTON_UP : BUTTON_DOWN;
    u16 now = 0;

    if (hypotf(x, y) < (float)(before != 0 ? ENDS : BEGINS))
        return 0;
    if (takes_part(x, y, before & across))
        now |= across;
    if (takes_part(y, x, before & down))
        now |= down;
    return now;
}

/* ---- the fingers ---- */

static bool may_steer(const TouchOffers *o, float x)
{
    return touch_offered(o, TOUCH_STICK) && finger_as(ROLE_STICK) == NULL && x < (float)nshvc_display_info().width / 2;
}

/* On a control the menus take, or whose hero is told when the finger is lifted. */
static void land_on_piece(const TouchOffers *o, Finger *f)
{
    enum { WAITS = 30 };

    f->role = ROLE_ONE;
    if (o->scene == SCENE_RING || o->scene == SCENE_MENU)
        piece_waits[f->piece] = WAITS;
    else if (f->piece == TOUCH_RING)
        PlayerWish(WISH_RING, o->hero);
    else if (f->piece == TOUCH_ALLY || f->piece == TOUCH_OTHER_ALLY)
        f->hero = o->ally[f->piece - TOUCH_ALLY];
}

static void land_on_picture(Finger *f, float x, float y)
{
    f->role = ROLE_PICTURE;
    picture_x = x;
    picture_y = y;
    lift_waits = 0;
    on_picture = (TouchFinger){ .number = on_picture.number + 1, .held = true };
    place_on_screen(x, y, &on_picture.from_x, &on_picture.from_y);
}

static void land(const TouchOffers *o, const TouchLayout *l, Finger *f, float x, float y)
{
    landed = shown = true;
    landed_x = x;
    landed_y = y;
    f->piece = piece_at(o, l, x, y);
    if (f->piece == TOUCH_PIECES && on_person(o, l, x, y))
        f->piece = TOUCH_PERSON;
    if (f->piece == TOUCH_PAUSE) {
        on_pause = true;
        return;
    }
    if (f->piece != TOUCH_PIECES) {
        land_on_piece(o, f);
    } else if (may_steer(o, x)) {
        f->role = ROLE_STICK;
        put_stick(l, x, y);
    } else if (o->scene == SCENE_TITLE || (o->scene == SCENE_EVENT && !o->asks)) {
        f->role = ROLE_GOES_ON;
    } else if ((o->scene == SCENE_EVENT || o->scene == SCENE_RING || o->scene == SCENE_MENU) && finger_as(ROLE_PICTURE) == NULL) {
        land_on_picture(f, x, y);
    }
}

/* The hero can have left the party since, or another game been loaded. */
static bool still_offered(const TouchOffers *o, const Finger *f)
{
    return f->hero != NULL && touch_offered(o, f->piece) && o->ally[f->piece - TOUCH_ALLY] == f->hero;
}

/* A portrait touched for a while: its hero is led. Lifted before that: his ring menu. */
static void hold_portrait(const TouchOffers *o, Finger *f)
{
    enum { LONG = 24 };                         /* updates */

    if (f->updates >= LONG && still_offered(o, f)) {
        PlayerWish(WISH_LEAD, f->hero);
        f->hero = NULL;
    }
}

static void lift(const TouchOffers *o, Finger *f)
{
    enum { WAITS = 30 };

    f->down = false;
    if (f->role == ROLE_PICTURE) {
        on_picture.held = false;
        lift_waits = o->scene == f->scene ? WAITS : 0;
    }
    if (still_offered(o, f))
        PlayerWish(WISH_RING, f->hero);
}

static void move_on_picture(const TouchLayout *l, float x, float y)
{
    enum { TAP = 9 };                           /* points */

    place_on_screen(x, y, &on_picture.x, &on_picture.y);
    if (hypotf(x - picture_x, y - picture_y) > TAP * l->point)
        on_picture.moved = true;
}

/* A finger that made a text go on is the stick once the map has its controls again. */
static void begin_to_steer(const TouchOffers *o, const TouchLayout *l, Finger *f, float x, float y)
{
    if (f->role != ROLE_GOES_ON || o->scene != SCENE_MAP || !may_steer(o, x))
        return;
    f->role = ROLE_STICK;
    put_stick(l, x, y);
}

/* What the finger holds where it is now. */
static void hold(const TouchOffers *o, const TouchLayout *l, Finger *f, float x, float y)
{
    f->updates++;
    begin_to_steer(o, l, f, x, y);
    if (f->role == ROLE_STICK) {
        lean(x, y, l->point);
        f->held = touch_offered(o, TOUCH_STICK) ? stick_directions(f->held) : 0;
        return;
    }
    if (f->role == ROLE_PICTURE)
        move_on_picture(l, x, y);
    f->held = f->role == ROLE_GOES_ON ? button_to_go_on(o) : button_of(o, f->piece);
    if (f->scene != o->scene || (o->asks && !f->asked) || (f->piece == TOUCH_SWITCH && f->other != o->other))
        f->held = 0;
    if (f->piece == TOUCH_ACT && touch_offered(o, TOUCH_KEEP_FACING) && outside(l, TOUCH_KEEP_FACING, x, y) == 0)
        f->held |= button_of(o, TOUCH_KEEP_FACING);
    hold_portrait(o, f);
}

static Finger *finger_with(s32 id)
{
    for (int i = 0; i < FINGERS; i++)
        if (fingers[i].down && fingers[i].id == id)
            return &fingers[i];
    return NULL;
}

static Finger *free_finger(void)
{
    for (int i = 0; i < FINGERS; i++)
        if (!fingers[i].down)
            return &fingers[i];
    return NULL;
}

static bool is_there(const nshvc_input *in, s32 id)
{
    for (int i = 0; i < in->touches; i++)
        if (in->touch[i].id == id)
            return true;
    return false;
}

/* The window has another shape: a phone was turned. Whatever a finger was on is elsewhere now, so it holds nothing until it lands anew. */
static void let_go_when_turned(const nshvc_display *d)
{
    const bool turned = d->width != width_before || d->height != height_before;

    width_before = d->width;
    height_before = d->height;
    if (!turned)
        return;
    for (int i = 0; i < FINGERS; i++) {
        fingers[i].role = ROLE_NONE;
        fingers[i].piece = TOUCH_PIECES;
        fingers[i].hero = NULL;
        fingers[i].held = 0;
    }
    on_picture.held = false;
    lift_waits = 0;
}

void touch_read(const nshvc_input *in)
{
    const nshvc_display d = nshvc_display_info();
    TouchOffers o;
    TouchLayout l;

    held = 0;
    on_pause = landed = false;
    if (d.width <= 0)
        return;
    let_go_when_turned(&d);
    o = touch_offers();
    let_wait(&o);
    for (int i = 0; i < FINGERS; i++)
        if (fingers[i].down && !is_there(in, fingers[i].id))
            lift(&o, &fingers[i]);
    if (in->touches == 0)
        return;
    l = touch_layout(&o);
    for (int t = 0; t < in->touches; t++) {
        const float x = in->touch[t].x, y = in->touch[t].y;
        Finger *f = finger_with(in->touch[t].id);

        if (f == NULL) {
            f = free_finger();
            if (f == NULL)
                continue;
            *f = (Finger){ .id = in->touch[t].id, .piece = TOUCH_PIECES, .scene = o.scene, .asked = o.asks, .other = o.other };
            land(&o, &l, f, x, y);
            f->down = true;
        }
        hold(&o, &l, f, x, y);
        held |= f->held;
    }
}

u16 touch_held(void) { return held; }

void touch_put_away(void) { shown = false; }

bool touch_shown(void) { return shown; }

bool touch_on_pause(void) { return on_pause; }

bool touch_landed(float *x, float *y)
{
    *x = landed_x;
    *y = landed_y;
    return landed;
}
