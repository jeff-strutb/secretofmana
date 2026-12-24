/* view.c: the size of the view, by the window's shape. */
#include "video/view.h"

#include "nshvc/nshvc.h"

KEEP_HERE View view;

/* Half of what a side is longer than the original's. A dot or less is only the rounding of the window's size. */
static int margin(long long length, int original, int most)
{
    int half = (int)((length - original) / 2);

    return half < 2 ? 0 : half > most ? most : half;
}

/* The original's 256 by 224 dots are shown at 4:3, and a dot keeps that shape. */
void view_choose(void)
{
    nshvc_display window = nshvc_display_info();
    long long w = window.width, h = window.height;

    if (w <= 0 || h <= 0)
        return;
    view = (View){ 0 };
    if (NARROWEST_HIGH * w < NARROWEST_WIDE * h) {
        w = NARROWEST_WIDE;
        h = NARROWEST_HIGH;
    }
    if (3 * w > 4 * h)
        view.x = margin(SCREEN_ACROSS * 3 * w / (4 * h), SCREEN_ACROSS, VIEW_X_MOST);
    else
        view.y = margin(SCREEN_DOWN * 4 * h / (3 * w), SCREEN_DOWN, VIEW_Y_MOST);
    if (view_is_larger() && view.x < VIEW_X_MOST)
        view.shape = (float)w / (float)h;       /* the picture fills it, by less than two dots more */
}
