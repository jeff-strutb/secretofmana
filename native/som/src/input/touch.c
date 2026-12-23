/* touch.c: fingers as the first player's buttons. */
#include "input/touch.h"

#include <math.h>

#include "nshvc/nshvc.h"

/* A phone or tablet: the controls are there before anything has been touched. */
#if defined(__ANDROID__) || (defined(__APPLE__) && defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__))
enum { TOUCH_DEVICE = 1 };
#else
enum { TOUCH_DEVICE = 0 };
#endif

enum { FINGERS = 10 };

/* What a finger does from where it landed until it is lifted. */
typedef enum Role { ROLE_NONE, ROLE_STICK, ROLE_FACE, ROLE_ONE } Role;
typedef struct Finger {
    s32 id;
    bool down;
    Role role;
    u16 button;                         /* that it holds now; ROLE_FACE changes it as the finger slides */
} Finger;

static KEEP_HERE Finger fingers[FINGERS];
static KEEP_HERE bool shown = TOUCH_DEVICE;
static KEEP_HERE bool on_pause, landed;
static KEEP_HERE float landed_x, landed_y;
static KEEP_HERE float stick_x, stick_y;     /* its middle, and how far the finger is from that, in points */
static KEEP_HERE float lean_x, lean_y;
static KEEP_HERE u16 held;

static const u16 button_of[TOUCH_PIECES] = {
    [TOUCH_A] = BUTTON_A, [TOUCH_B] = BUTTON_B, [TOUCH_X] = BUTTON_X, [TOUCH_Y] = BUTTON_Y, [TOUCH_L] = BUTTON_L, [TOUCH_R] = BUTTON_R,
    [TOUCH_SELECT] = BUTTON_SELECT, [TOUCH_START] = BUTTON_START
};

/* ---- the places ---- */

enum { STICK_HALF = 60, KNOB_HALF = 26, FACE_HALF = 28, FACE_APART = 48, SMALL_HIGH = 15, EDGE = 14 };

static bool has_role(Role role)
{
    for (int i = 0; i < FINGERS; i++)
        if (fingers[i].down && fingers[i].role == role)
            return true;
    return false;
}

/* A point is a 375th of the screen's shorter side, as on a small phone; on a tablet it is no more than the system's own by a third, so that
   thumbs still reach. */
static float point_size(const nshvc_display *d)
{
    float point = (float)(d->width < d->height ? d->width : d->height) / 375;

    return TOUCH_DEVICE && d->scale > 0 ? fminf(point, d->scale * 1.35f) : point;
}

TouchLayout touch_layout(void)
{
    const nshvc_display d = nshvc_display_info();
    const float p = point_size(&d);
    const float left = d.safe_left + EDGE * p, right = (float)d.width - d.safe_right - EDGE * p;
    const float top = d.safe_top + EDGE * p, bottom = (float)d.height - d.safe_bottom - EDGE * p;
    const float face_x = right - (FACE_APART + FACE_HALF) * p, face_y = bottom - (FACE_APART + FACE_HALF) * p;
    const float shoulder_y = face_y - (FACE_APART + FACE_HALF + 24) * p;
    TouchLayout l = { .point = p };

    l.piece[TOUCH_B] = (TouchPlace){ face_x, face_y + FACE_APART * p, FACE_HALF * p, FACE_HALF * p };
    l.piece[TOUCH_A] = (TouchPlace){ face_x + FACE_APART * p, face_y, FACE_HALF * p, FACE_HALF * p };
    l.piece[TOUCH_Y] = (TouchPlace){ face_x - FACE_APART * p, face_y, FACE_HALF * p, FACE_HALF * p };
    l.piece[TOUCH_X] = (TouchPlace){ face_x, face_y - FACE_APART * p, FACE_HALF * p, FACE_HALF * p };
    l.piece[TOUCH_L] = (TouchPlace){ left + 34 * p, shoulder_y, 34 * p, 17 * p };
    l.piece[TOUCH_R] = (TouchPlace){ right - 34 * p, shoulder_y, 34 * p, 17 * p };
    l.piece[TOUCH_SELECT] = (TouchPlace){ left + 34 * p, top + SMALL_HIGH * p, 34 * p, SMALL_HIGH * p };
    l.piece[TOUCH_PAUSE] = (TouchPlace){ right - 17 * p, top + SMALL_HIGH * p, 17 * p, SMALL_HIGH * p };
    l.piece[TOUCH_START] = (TouchPlace){ right - (34 + 12 + 30) * p, top + SMALL_HIGH * p, 30 * p, SMALL_HIGH * p };
    l.piece[TOUCH_STICK] = (TouchPlace){ left + (STICK_HALF + 6) * p, bottom - (STICK_HALF + 6) * p, STICK_HALF * p, STICK_HALF * p };
    if (has_role(ROLE_STICK)) {
        l.piece[TOUCH_STICK].x = stick_x;
        l.piece[TOUCH_STICK].y = stick_y;
    }
    l.piece[TOUCH_KNOB] = l.piece[TOUCH_STICK];
    l.piece[TOUCH_KNOB].w = l.piece[TOUCH_KNOB].h = KNOB_HALF * p;
    if (has_role(ROLE_STICK)) {
        l.piece[TOUCH_KNOB].x += lean_x * p;
        l.piece[TOUCH_KNOB].y += lean_y * p;
    }
    return l;
}

/* ---- the fingers ---- */

/* Near enough: a little round the button counts too. */
static bool is_on(const TouchLayout *l, TouchPiece piece, float x, float y)
{
    enum { ROUND = 10 };
    const TouchPlace *at = &l->piece[piece];

    return fabsf(x - at->x) <= at->w + ROUND * l->point && fabsf(y - at->y) <= at->h + ROUND * l->point;
}

/* The nearest of the four buttons, from anywhere round them; 0 when it is far from all. */
static u16 face_at(const TouchLayout *l, float x, float y)
{
    enum { REACH = 50 };
    float least = REACH * l->point;
    u16 nearest = 0;

    for (TouchPiece piece = TOUCH_A; piece <= TOUCH_Y; piece++) {
        float away = hypotf(x - l->piece[piece].x, y - l->piece[piece].y);

        if (away < least) {
            least = away;
            nearest = button_of[piece];
        }
    }
    return nearest;
}

/* The middle goes where the finger lands, but no further out than where the stick can be seen whole. */
static void place_stick(const TouchLayout *l, float x, float y)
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

/* Eight ways, each an eighth of the circle. */
static u16 stick_directions(void)
{
    enum { REST = 14 };
    const float x = fabsf(lean_x), y = fabsf(lean_y), aslant = 0.4142f;         /* the tangent of 22.5 degrees */
    u16 now = 0;

    if (hypotf(x, y) < REST)
        return 0;
    if (x > y * aslant)
        now |= lean_x < 0 ? BUTTON_LEFT : BUTTON_RIGHT;
    if (y > x * aslant)
        now |= lean_y < 0 ? BUTTON_UP : BUTTON_DOWN;
    return now;
}

static void land(const TouchLayout *l, Finger *f, float x, float y)
{
    landed = shown = true;
    landed_x = x;
    landed_y = y;
    f->role = ROLE_NONE;
    f->button = 0;
    if (is_on(l, TOUCH_PAUSE, x, y)) {
        on_pause = true;
        return;
    }
    for (TouchPiece piece = TOUCH_L; piece <= TOUCH_START; piece++) {
        if (is_on(l, piece, x, y)) {
            f->role = ROLE_ONE;
            f->button = button_of[piece];
            return;
        }
    }
    if (face_at(l, x, y) != 0) {
        f->role = ROLE_FACE;
    } else if (x < (float)nshvc_display_info().width / 2 && !has_role(ROLE_STICK)) {
        f->role = ROLE_STICK;
        place_stick(l, x, y);
    }
}

static const Finger *finger_with(s32 id)
{
    for (int i = 0; i < FINGERS; i++)
        if (fingers[i].down && fingers[i].id == id)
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
    TouchLayout l;

    held = 0;
    on_pause = landed = false;
    for (int i = 0; i < FINGERS; i++)
        fingers[i].down = fingers[i].down && is_there(in, fingers[i].id);
    if (in->touches == 0 || nshvc_display_info().width <= 0)
        return;
    l = touch_layout();
    for (int t = 0; t < in->touches; t++) {
        const float x = in->touch[t].x, y = in->touch[t].y;
        Finger *f = (Finger *)finger_with(in->touch[t].id);

        for (int i = 0; i < FINGERS && f == NULL; i++) {
            if (!fingers[i].down) {
                f = &fingers[i];
                f->id = in->touch[t].id;
                land(&l, f, x, y);
                f->down = true;
            }
        }
        if (f == NULL)
            continue;
        if (f->role == ROLE_FACE) {
            f->button = face_at(&l, x, y);
        } else if (f->role == ROLE_STICK) {
            lean(x, y, l.point);
            f->button = stick_directions();
        }
        held |= f->button;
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

bool touch_presses(TouchPiece piece)
{
    if (piece == TOUCH_STICK || piece == TOUCH_KNOB)
        return has_role(ROLE_STICK);
    return (held & button_of[piece]) != 0;
}
