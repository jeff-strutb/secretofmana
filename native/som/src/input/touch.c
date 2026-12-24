/* touch.c: fingers as the first player's buttons, and as what no button asks for. */
#include "input/touch.h"

#include <math.h>

#include "engine/pads.h"
#include "engine/players.h"
#include "input/told.h"
#include "nshvc/nshvc.h"
#include "pause/canvas.h"
#include "plus/plus.h"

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
    TouchPiece slid_to;                 /* what it holds besides the weapon */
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
/* in this update */
static KEEP_HERE bool lifted;
static KEEP_HERE u32 landed_on;
static KEEP_HERE float on_piece_x, on_piece_y;  /* where on the last of those, from 0 to 1 */
static KEEP_HERE int wished;
static KEEP_HERE Actor *wished_hero;            /* NULL: nothing is wished */

/* ---- what the game is told ---- */

TouchFinger touch_finger(void) { return on_picture; }
bool touch_lifted(void) { return lifted; }
u32 touch_landed_on(void) { return landed_on; }

void touch_landed_where(float *x, float *y)
{
    *x = on_piece_x < 0 ? 0 : on_piece_x > 1 ? 1 : on_piece_x;
    *y = on_piece_y < 0 ? 0 : on_piece_y > 1 ? 1 : on_piece_y;
}

bool touch_wish(TouchWish *w)
{
    *w = (TouchWish){ wished, wished_hero };
    return wished_hero != NULL;
}

void touch_wish_for(int what, Actor *hero)
{
    wished = what;
    wished_hero = hero;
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
        if (fingers[i].down && (fingers[i].piece == piece || fingers[i].slid_to == piece) && fingers[i].updates > longest)
            longest = fingers[i].updates;
    return longest;
}

bool touch_presses(TouchPiece piece)
{
    if (piece == TOUCH_STICK || piece == TOUCH_KNOB)
        return finger_as(ROLE_STICK) != NULL;
    return touch_holds(piece) > 0;
}

/* The menus ask what was touched, and nothing of it is a button. */
static bool takes_pieces(TouchScene scene) { return scene == SCENE_RING || scene == SCENE_MENU || scene == SCENE_QUICK; }

/* Each does what it says, wherever the player has put that in the game's own controller screen. */
static u16 button_of(const TouchOffers *o, TouchPiece piece)
{
    static const u16 buttons[TOUCH_PIECES] = {
        [TOUCH_PERSON] = BUTTON_B, [TOUCH_ACT] = BUTTON_B,
        [TOUCH_RUN] = BUTTON_A, [TOUCH_KEEP_FACING] = BUTTON_L, [TOUCH_JOIN] = BUTTON_START, [TOUCH_RISE] = BUTTON_A, [TOUCH_SINK] = BUTTON_B,
        [TOUCH_MAP] = BUTTON_START, [TOUCH_BLOCK] = BUTTON_R
    };
    /* there A flies on, and Start has the flat map */
    const bool plus_flight = o->scene == SCENE_FLIGHT && plus(PLUS_ENHANCED_WORLD_MAP);
    const u16 button = plus_flight && piece == TOUCH_RISE ? BUTTON_X
        : plus_flight && piece == TOUCH_MAP ? BUTTON_SELECT
        : piece == TOUCH_BACK ? o->back
        : piece == TOUCH_SWITCH ? o->other
        : piece < TOUCH_PIECES ? buttons[piece] : 0;

    if (button == 0 || takes_pieces(o->scene))
        return 0;
    return pad_button_for(player_here(), button);
}

/* A choice that comes up under a finger is not made by it. */
static u16 button_to_go_on(const TouchOffers *o)
{
    if (o->scene == SCENE_TITLE)
        return BUTTON_START;
    return o->scene == SCENE_EVENT && !o->asks ? pad_button_for(player_here(), BUTTON_B) : 0;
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

/* "New Game +": on the hero the player leads, who blocks as long as he is held. */
static bool on_own_hero(const TouchOffers *o, float x, float y)
{
    enum { NEAR = 16 };                         /* dots */
    int at_x, at_y;

    if (!touch_offered(o, TOUCH_BLOCK))
        return false;
    place_on_screen(x, y, &at_x, &at_y);
    return hypotf((float)(at_x - o->hero->screen_x), (float)(at_y - (o->hero->screen_y - o->hero->lift - NEAR))) < NEAR;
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
static void land_on_piece(const TouchOffers *o, const TouchPlace *at, Finger *f, float x, float y)
{
    f->role = ROLE_ONE;
    if (takes_pieces(o->scene) || f->piece == TOUCH_SECOND || f->piece == TOUCH_QUICK) {
        landed_on |= 1u << f->piece;
        on_piece_x = (x - at->x) / at->w / 2 + 0.5f;
        on_piece_y = (y - at->y) / at->h / 2 + 0.5f;
    }
    else if (f->piece == TOUCH_RING)
        touch_wish_for(WISH_RING, o->hero);
    else if (f->piece == TOUCH_ALLY || f->piece == TOUCH_OTHER_ALLY)
        f->hero = o->ally[f->piece - TOUCH_ALLY];
}

static void land_on_picture(Finger *f, float x, float y)
{
    f->role = ROLE_PICTURE;
    picture_x = x;
    picture_y = y;
    lifted = false;
    on_picture = (TouchFinger){ .number = on_picture.number == 255 ? 1 : on_picture.number + 1, .held = true };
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
    if (f->piece == TOUCH_PIECES && on_own_hero(o, x, y))
        f->piece = TOUCH_BLOCK;
    if (f->piece == TOUCH_PAUSE) {
        on_pause = true;
        return;
    }
    if (f->piece != TOUCH_PIECES) {
        land_on_piece(o, &l->piece[f->piece], f, x, y);
    } else if (may_steer(o, x)) {
        f->role = ROLE_STICK;
        put_stick(l, x, y);
    } else if (o->scene == SCENE_TITLE || (o->scene == SCENE_EVENT && !o->asks)) {
        f->role = ROLE_GOES_ON;
    } else if ((o->scene == SCENE_EVENT || takes_pieces(o->scene)) && finger_as(ROLE_PICTURE) == NULL) {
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
        touch_wish_for(WISH_LEAD, f->hero);
        f->hero = NULL;
    }
}

static void lift(const TouchOffers *o, Finger *f)
{
    f->down = false;
    if (f->role == ROLE_PICTURE) {
        on_picture.held = false;
        lifted = o->scene == f->scene;
    }
    if (still_offered(o, f))
        touch_wish_for(WISH_RING, f->hero);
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

/* The thumb slides from the weapon to what a pad's player holds with another finger, and the weapon stays held. */
static TouchPiece slid_to(const TouchOffers *o, const TouchLayout *l, const Finger *f, float x, float y)
{
    static const TouchPiece goes_with[] = { TOUCH_KEEP_FACING, TOUCH_BLOCK };

    if (f->piece == TOUCH_ACT && f->scene == o->scene)
        for (int i = 0; i < COUNT(goes_with); i++)
            if (touch_offered(o, goes_with[i]) && outside(l, goes_with[i], x, y) == 0)
                return goes_with[i];
    return TOUCH_PIECES;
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
    f->slid_to = slid_to(o, l, f, x, y);
    f->held |= button_of(o, f->slid_to);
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

void touch_read(const nshvc_input *in)
{
    TouchOffers o;
    TouchLayout l;

    held = 0;
    on_pause = landed = lifted = false;
    landed_on = 0;
    wished_hero = NULL;
    if (nshvc_display_info().width <= 0)
        return;
    o = touch_offers();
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
            *f = (Finger){ .id = in->touch[t].id, .piece = TOUCH_PIECES, .slid_to = TOUCH_PIECES, .scene = o.scene, .asked = o.asks,
                           .other = o.other };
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
