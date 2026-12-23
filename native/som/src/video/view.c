/* view.c: the size of the view, by the window's shape. */
#include "video/view.h"

#include <math.h>

#include "nshvc/nshvc.h"

KEEP_HERE View view;

/* Half of what a side is longer than the original's. A dot or less is only the rounding of the window's size. */
static int margin(long long length, int original, int most)
{
    int half = (int)((length - original) / 2);

    return half < 2 ? 0 : half > most ? most : half;
}

/* What covers the lower edge of the glass, a phone's line for going home or a bar of the system, does not lie on the heroes' points. */
static int foot_of_view(const nshvc_display *window)
{
    enum { FREE_BELOW = 7 };        /* lines under the points that show nothing of them */
    const float dot = (float)window->height / (float)(SCREEN_DOWN + 2 * view.y);
    const int covered = (int)ceilf(window->safe_bottom / dot) - FREE_BELOW;

    return covered <= 0 ? view.y : covered >= view.y ? 0 : view.y - covered;
}

/* The original's 256 by 224 dots are shown at 4:3, and a dot keeps that shape. */
void view_choose(void)
{
    nshvc_display window = nshvc_display_info();
    long long w = window.width, h = window.height;

    if (w <= 0 || h <= 0)
        return;
    view = (View){ 0 };
    if (3 * w > 4 * h)
        view.x = margin(SCREEN_ACROSS * 3 * w / (4 * h), SCREEN_ACROSS, VIEW_X_MOST);
    else
        view.y = margin(SCREEN_DOWN * 4 * h / (3 * w), SCREEN_DOWN, VIEW_Y_MOST);
    view.foot = foot_of_view(&window);
    if (view_is_larger() && view.x < VIEW_X_MOST && view.y < VIEW_Y_MOST)
        view.shape = (float)w / (float)h;       /* the picture fills it, by less than two dots more */
}
