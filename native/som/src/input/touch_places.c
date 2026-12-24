/* touch_places.c: where the controls are on the glass, for the shape of the screen and what of it is free. */
#include "input/touch.h"

#include <math.h>

#include "engine/views.h"
#include "nshvc/nshvc.h"
#include "pause/canvas.h"

enum { KNOB_HALF = 26, EDGE = 14 };             /* points */
enum { WINDOW = 32, SMALL = 24, LARGE = 48, LABELLED = 38, GAP = 6 };      /* dots: windows are of whole cells */

TouchSize touch_size(TouchPiece piece)
{
    static const TouchSize sizes[TOUCH_PIECES] = {
        [TOUCH_PERSON] = { SMALL, 20 }, [TOUCH_ACT] = { LARGE, LARGE }, [TOUCH_BACK] = { 40, WINDOW }, [TOUCH_RUN] = { WINDOW, LABELLED },
        [TOUCH_RING] = { WINDOW, LABELLED }, [TOUCH_JOIN] = { LARGE, WINDOW }, [TOUCH_PAUSE] = { SMALL, SMALL }, [TOUCH_ALL] = { LARGE, WINDOW },
        [TOUCH_DONE] = { LARGE, WINDOW }, [TOUCH_ERASE] = { LARGE, WINDOW }, [TOUCH_SWITCH] = { LARGE, WINDOW }, [TOUCH_MAP] = { LARGE, WINDOW },
        [TOUCH_QUICK] = { WINDOW, LABELLED }, [TOUCH_BLOCK] = { WINDOW, LABELLED }, [TOUCH_BAG] = { WINDOW, LABELLED },
        [TOUCH_SET_SECOND] = { 40, WINDOW },
        [TOUCH_STATUS] = { LARGE, WINDOW }, [TOUCH_PANEL] = { 112, 88 },
        [TOUCH_RISE] = { LARGE, LABELLED }, [TOUCH_SINK] = { LARGE, LABELLED }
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

/* The weapon in the corner where the thumb rests; running and the ring menu beside it, over it what keeps the facing. In a "New Game +"
   blocking is there, as near as running, and what keeps the facing has the place of the ring menu. */
static void place_on_map(TouchLayout *l, const Free *f, bool blocks)
{
    enum { BESIDE = LARGE + GAP + WINDOW / 2 };
    const float upper = f->top + (float)(WINDOW / 2 * l->down);

    l->piece[TOUCH_ACT] = from_corner(l, f, TOUCH_ACT, LARGE / 2, LARGE / 2);
    l->piece[TOUCH_JOIN] = from_corner(l, f, TOUCH_JOIN, LARGE / 2, WINDOW / 2);
    l->piece[TOUCH_RUN] = from_corner(l, f, TOUCH_RUN, BESIDE, LABELLED / 2);
    l->piece[TOUCH_BACK] = from_corner(l, f, TOUCH_BACK, LARGE + GAP + 40 / 2, WINDOW / 2);
    l->piece[TOUCH_RING] = from_corner(l, f, TOUCH_RING, BESIDE, LABELLED + GAP + LABELLED / 2);
    l->piece[TOUCH_KEEP_FACING] = from_corner(l, f, TOUCH_KEEP_FACING, LARGE / 2, LARGE + GAP + WINDOW / 2);
    if (blocks)
        l->piece[TOUCH_KEEP_FACING] = from_corner(l, f, TOUCH_KEEP_FACING, BESIDE, LABELLED + GAP + WINDOW / 2);
    l->piece[TOUCH_BLOCK] = from_corner(l, f, TOUCH_BLOCK, LARGE / 2, LARGE + GAP + LABELLED / 2);
    l->piece[TOUCH_SECOND] = from_corner(l, f, TOUCH_SECOND, LARGE / 2, LARGE + GAP + LABELLED + GAP + WINDOW / 2);
    l->piece[TOUCH_QUICK] = from_corner(l, f, TOUCH_QUICK, BESIDE, 2 * (LABELLED + GAP) + LABELLED / 2);
    l->piece[TOUCH_SET_SECOND] = from_corner(l, f, TOUCH_SET_SECOND, LARGE + GAP + 40 / 2, WINDOW + GAP + WINDOW / 2);
    l->piece[TOUCH_ALLY] = place(l, TOUCH_ALLY, f->left + (float)(WINDOW / 2 * l->across), upper);
    l->piece[TOUCH_OTHER_ALLY] = place(l, TOUCH_OTHER_ALLY, f->left + (float)((WINDOW + GAP + WINDOW / 2) * l->across), upper);
}

/* Back in the corner, the panel over it, and beside that whose spells they are, or the items. */
static void place_in_quick(TouchLayout *l, const Free *f)
{
    enum { PANEL_WIDE = 112, PANEL_HIGH = 88, OVER = WINDOW + GAP, BESIDE = PANEL_WIDE + GAP + WINDOW / 2 };

    l->piece[TOUCH_BACK] = from_corner(l, f, TOUCH_BACK, 40 / 2, WINDOW / 2);
    l->piece[TOUCH_ALL] = from_corner(l, f, TOUCH_ALL, LARGE / 2, OVER + WINDOW / 2);
    l->piece[TOUCH_PANEL] = from_corner(l, f, TOUCH_PANEL, PANEL_WIDE / 2, OVER + PANEL_HIGH / 2);
    l->piece[TOUCH_BAG] = from_corner(l, f, TOUCH_BAG, BESIDE, LABELLED / 2);
    l->piece[TOUCH_OTHER_ALLY] = from_corner(l, f, TOUCH_OTHER_ALLY, BESIDE, LABELLED + GAP + WINDOW / 2);
    l->piece[TOUCH_ALLY] = from_corner(l, f, TOUCH_ALLY, BESIDE, LABELLED + GAP + OVER + WINDOW / 2);
}

/* Over what chooses and goes back: the rings above and below, and all targets. The heroes one under the other, clear of the caption. */
static void place_in_ring(TouchLayout *l, const Free *f)
{
    enum { OVER = LARGE + GAP + WINDOW / 2 };

    l->piece[TOUCH_KIND_BEFORE] = from_corner(l, f, TOUCH_KIND_BEFORE, WINDOW / 2, OVER);
    l->piece[TOUCH_NEXT_KIND] = from_corner(l, f, TOUCH_NEXT_KIND, WINDOW / 2, OVER + WINDOW + GAP);
    l->piece[TOUCH_ALL] = from_corner(l, f, TOUCH_ALL, LARGE / 2, OVER);
    l->piece[TOUCH_OTHER_ALLY] = l->piece[TOUCH_ALLY];
    l->piece[TOUCH_OTHER_ALLY].y += (float)((WINDOW + GAP) * l->down);
}

/* One over the other beside the menu, the heroes on the other side. */
static void place_in_menu(TouchLayout *l, const Free *f)
{
    enum { STEP = WINDOW + GAP, FIRST = WINDOW / 2 };
    const float left = f->left + (float)(WINDOW / 2 * l->across), low = f->bottom - (float)(WINDOW / 2 * l->down);

    l->piece[TOUCH_BACK] = from_corner(l, f, TOUCH_BACK, 40 / 2, FIRST);
    l->piece[TOUCH_ERASE] = from_corner(l, f, TOUCH_ERASE, LARGE / 2, FIRST);
    l->piece[TOUCH_DONE] = from_corner(l, f, TOUCH_DONE, LARGE / 2, FIRST + STEP);
    l->piece[TOUCH_SWITCH] = from_corner(l, f, TOUCH_SWITCH, LARGE / 2, FIRST + STEP);
    l->piece[TOUCH_STATUS] = from_corner(l, f, TOUCH_STATUS, LARGE / 2, FIRST + 2 * STEP);
    l->piece[TOUCH_ALLY] = place(l, TOUCH_ALLY, left, low - (float)(STEP * l->down));
    l->piece[TOUCH_OTHER_ALLY] = place(l, TOUCH_OTHER_ALLY, left, low);
}

/* Rising over sinking where the thumb rests, the two views beside them. */
static void place_in_flight(TouchLayout *l, const Free *f)
{
    enum { BESIDE = LARGE + GAP + LARGE / 2 };

    l->piece[TOUCH_SINK] = from_corner(l, f, TOUCH_SINK, LARGE / 2, LABELLED / 2);
    l->piece[TOUCH_RISE] = from_corner(l, f, TOUCH_RISE, LARGE / 2, LABELLED + GAP + LABELLED / 2);
    l->piece[TOUCH_SWITCH] = from_corner(l, f, TOUCH_SWITCH, BESIDE, WINDOW / 2);
    l->piece[TOUCH_MAP] = from_corner(l, f, TOUCH_MAP, BESIDE, WINDOW + GAP + WINDOW / 2);
}

/* Over the head of whom the hero can talk to. */
static TouchPlace place_of_bubble(const TouchLayout *l, const Actor *person)
{
    int highest = 0, across, down;
    float x, y;
    TouchPlace at = place(l, TOUCH_PERSON, 0, 0);

    for (int i = 0; i < person->body_pieces; i++)
        if (person->body_list_made[i].y < highest)
            highest = person->body_list_made[i].y;
    ViewsOffset(&across, &down);
    if (!place_in_window((float)(person->screen_x + across), (float)(person->screen_y + down - person->height - person->lift + highest), &x, &y))
        return at;
    at.x = x;
    at.y = fmaxf(y - at.h, at.h);
    return at;
}

static void place_stick(TouchLayout *l, const Free *f, bool in_air)
{
    const float half = STICK_HALF * l->point, knob = KNOB_HALF * l->point;
    const float bottom = in_air ? f->bottom : over_status_line(l, f->bottom, f->left, f->left + 2 * half);
    float x = f->left + half, y = bottom - half, lean_x = 0, lean_y = 0;

    touch_steers(&x, &y, &lean_x, &lean_y);
    l->piece[TOUCH_STICK] = (TouchPlace){ x, y, half, half };
    l->piece[TOUCH_KNOB] = (TouchPlace){ x + lean_x * l->point, y + lean_y * l->point, knob, knob };
}

TouchLayout touch_layout(const TouchOffers *o)
{
    enum { WIDEST = LARGE + GAP + 40 };
    const bool on_map = o->scene != SCENE_MENU && o->scene != SCENE_FLIGHT && o->scene != SCENE_WORLD;
    const nshvc_display d = nshvc_display_info();
    const float p = point_size(&d);
    TouchLayout l = { .point = p, .down = (int)fmaxf(roundf(p * 1.5f), 1) };
    Free f = {
        d.safe_left + EDGE * p, (float)d.width - d.safe_right - EDGE * p, d.safe_top + EDGE * p, (float)d.height - d.safe_bottom - EDGE * p
    };

    l.across = 2 * (int)fmaxf(roundf((float)l.down * 7 / 12), 1);       /* even, as the letters have dots of half the width */
    place_stick(&l, &f, !on_map);
    l.piece[TOUCH_PAUSE] = place(&l, TOUCH_PAUSE, f.right - (float)(SMALL / 2 * l.across), f.top + (float)(SMALL / 2 * l.down));
    if (on_map)
        f.bottom = over_status_line(&l, f.bottom, f.right - (float)(WIDEST * l.across), f.right);
    place_on_map(&l, &f, touch_offered(o, TOUCH_BLOCK));
    if (o->scene == SCENE_RING)
        place_in_ring(&l, &f);
    if (o->scene == SCENE_QUICK)
        place_in_quick(&l, &f);
    if (o->scene == SCENE_FLIGHT)
        place_in_flight(&l, &f);
    else if (!on_map)
        place_in_menu(&l, &f);
    l.piece[TOUCH_PERSON] = o->person != NULL ? place_of_bubble(&l, o->person) : place(&l, TOUCH_PERSON, 0, 0);
    return l;
}
