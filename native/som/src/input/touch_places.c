/* touch_places.c: where the controls are on the glass, for the shape of the screen and what of it is free. */
#include "input/touch.h"

#include <math.h>

#include "nshvc/nshvc.h"
#include "pause/canvas.h"

enum { KNOB_HALF = 26, EDGE = 14 };             /* points */
enum { WINDOW = 32, SMALL = 24, LARGE = 48, LABELLED = 38, GAP = 6 };      /* dots: windows are of whole cells */

TouchSize touch_size(TouchPiece piece)
{
    static const TouchSize sizes[TOUCH_PIECES] = {
        [TOUCH_L] = { 40, SMALL }, [TOUCH_R] = { 40, SMALL }, [TOUCH_SELECT] = { LARGE, SMALL }, [TOUCH_START] = { LARGE, SMALL },
        [TOUCH_PERSON] = { SMALL, 20 }, [TOUCH_ACT] = { LARGE, LARGE }, [TOUCH_BACK] = { 40, WINDOW }, [TOUCH_RUN] = { WINDOW, LABELLED },
        [TOUCH_RING] = { WINDOW, LABELLED }, [TOUCH_JOIN] = { LARGE, WINDOW }, [TOUCH_PAUSE] = { SMALL, SMALL }
    };

    return sizes[piece].w != 0 ? sizes[piece] : (TouchSize){ WINDOW, WINDOW };
}

/* A point is a 375th of the screen's shorter side, as on a small phone; on a tablet it is no more than the system's own by a third, so that
   thumbs still reach. */
static float point_size(const nshvc_display *d)
{
    float point = (float)(d->width < d->height ? d->width : d->height) / 375;

    return TOUCH_DEVICE && d->scale > 0 ? fminf(point, d->scale * 1.35f) : point;
}

/* The part of the glass the controls may use. */
typedef struct Free { float left, right, top, bottom; } Free;

static TouchPlace place(const TouchLayout *l, TouchPiece piece, float x, float y)
{
    TouchSize size = touch_size(piece);

    return (TouchPlace){ x, y, (float)(size.w * l->across) / 2, (float)(size.h * l->down) / 2 };
}

/* A place counted in dots from the lower right corner. */
static TouchPlace from_corner(const TouchLayout *l, const Free *f, TouchPiece piece, int x, int y)
{
    return place(l, piece, f->right - (float)(x * l->across), f->bottom - (float)(y * l->down));
}

/* What stands beside the thumb stays over the line with the heroes' points, where that reaches so far to the side. */
static float over_status_line(const TouchLayout *l, float bottom, float from, float to)
{
    enum { LINE = 197, FIRST = 22, LAST = 234 };        /* on the original's screen */
    const float line = (float)(LINE + view.y);          /* at the foot of the view, however high that is */
    float left, right, top;

    if (!place_in_window(FIRST, line, &left, &top) || !place_in_window(LAST, line, &right, &top) || to < left || from > right)
        return bottom;
    return fminf(bottom, top - (float)(2 * l->down));
}

/* The four buttons as on the console's pad, L and R over them, Select and Start in the upper corners; Start under the pause button, clear
   of the ring menu's caption. */
static void place_pad(TouchLayout *l, const Free *f)
{
    enum { APART = 34, MIDDLE = APART + WINDOW / 2, SHOULDERS = MIDDLE + APART + WINDOW / 2 + GAP + SMALL / 2 };
    const float left = f->left + (float)(20 * l->across), upper = f->top + (float)(SMALL / 2 * l->down);

    l->piece[TOUCH_B] = from_corner(l, f, TOUCH_B, MIDDLE, MIDDLE - APART);
    l->piece[TOUCH_A] = from_corner(l, f, TOUCH_A, MIDDLE - APART, MIDDLE);
    l->piece[TOUCH_Y] = from_corner(l, f, TOUCH_Y, MIDDLE + APART, MIDDLE);
    l->piece[TOUCH_X] = from_corner(l, f, TOUCH_X, MIDDLE, MIDDLE + APART);
    l->piece[TOUCH_R] = from_corner(l, f, TOUCH_R, 20, SHOULDERS);
    l->piece[TOUCH_L] = place(l, TOUCH_L, left, l->piece[TOUCH_R].y);
    l->piece[TOUCH_SELECT] = place(l, TOUCH_SELECT, f->left + (float)(LARGE / 2 * l->across), upper);
    l->piece[TOUCH_START] = place(l, TOUCH_START, f->right - (float)(LARGE / 2 * l->across), upper + (float)((SMALL + GAP / 2) * l->down));
}

/* The weapon in the corner where the thumb rests; running and the ring menu beside it, what keeps the facing over it. */
static void place_on_map(TouchLayout *l, const Free *f)
{
    enum { BESIDE = LARGE + GAP + WINDOW / 2 };
    const float upper = f->top + (float)(WINDOW / 2 * l->down);

    l->piece[TOUCH_ACT] = from_corner(l, f, TOUCH_ACT, LARGE / 2, LARGE / 2);
    l->piece[TOUCH_JOIN] = from_corner(l, f, TOUCH_JOIN, LARGE / 2, WINDOW / 2);
    l->piece[TOUCH_RUN] = from_corner(l, f, TOUCH_RUN, BESIDE, LABELLED / 2);
    l->piece[TOUCH_BACK] = from_corner(l, f, TOUCH_BACK, LARGE + GAP + 40 / 2, WINDOW / 2);
    l->piece[TOUCH_RING] = from_corner(l, f, TOUCH_RING, BESIDE, LABELLED + GAP + LABELLED / 2);
    l->piece[TOUCH_KEEP_FACING] = from_corner(l, f, TOUCH_KEEP_FACING, LARGE / 2, LARGE + GAP + WINDOW / 2);
    l->piece[TOUCH_ALLY] = place(l, TOUCH_ALLY, f->left + (float)(WINDOW / 2 * l->across), upper);
    l->piece[TOUCH_OTHER_ALLY] = place(l, TOUCH_OTHER_ALLY, f->left + (float)((WINDOW + GAP + WINDOW / 2) * l->across), upper);
}

/* Over the head of whom the hero can talk to. */
static TouchPlace place_of_bubble(const TouchLayout *l, const Actor *person)
{
    int highest = 0;
    float x, y;
    TouchPlace at = place(l, TOUCH_PERSON, 0, 0);

    for (int i = 0; i < person->body_pieces; i++)
        if (person->body_list_made[i].y < highest)
            highest = person->body_list_made[i].y;
    if (!place_in_window((float)person->screen_x, (float)(person->screen_y - person->height - person->lift + highest), &x, &y))
        return at;
    at.x = x;
    at.y = fmaxf(y - at.h, at.h);
    return at;
}

static void place_stick(TouchLayout *l, const Free *f)
{
    const float half = STICK_HALF * l->point, knob = KNOB_HALF * l->point;
    const float bottom = over_status_line(l, f->bottom, f->left, f->left + 2 * half);
    float x = f->left + half, y = bottom - half, lean_x = 0, lean_y = 0;

    touch_steers(&x, &y, &lean_x, &lean_y);
    l->piece[TOUCH_STICK] = (TouchPlace){ x, y, half, half };
    l->piece[TOUCH_KNOB] = (TouchPlace){ x + lean_x * l->point, y + lean_y * l->point, knob, knob };
}

TouchLayout touch_layout(const TouchOffers *o)
{
    enum { WIDEST = LARGE + GAP + 40 };
    const nshvc_display d = nshvc_display_info();
    const float p = point_size(&d);
    TouchLayout l = { .point = p, .down = (int)fmaxf(roundf(p * 1.5f), 1) };
    Free f = {
        d.safe_left + EDGE * p, (float)d.width - d.safe_right - EDGE * p, d.safe_top + EDGE * p, (float)d.height - d.safe_bottom - EDGE * p
    };

    l.across = 2 * (int)fmaxf(roundf((float)l.down * 7 / 12), 1);       /* even, as the letters have dots of half the width */
    place_stick(&l, &f);
    l.piece[TOUCH_PAUSE] = place(&l, TOUCH_PAUSE, f.right - (float)(SMALL / 2 * l.across), f.top + (float)(SMALL / 2 * l.down));
    f.bottom = over_status_line(&l, f.bottom, f.right - (float)(WIDEST * l.across), f.right);
    place_pad(&l, &f);
    place_on_map(&l, &f);
    l.piece[TOUCH_PERSON] = o->person != NULL ? place_of_bubble(&l, o->person) : place(&l, TOUCH_PERSON, 0, 0);
    return l;
}
