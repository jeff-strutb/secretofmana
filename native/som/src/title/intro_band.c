/* The band of lines in the middle of the intro's screen in which the scenery and the flyers show. */
#include "title/intro.h"

#include "data/data.h"
#include "video/video.h"

enum { OPEN = 64 };             /* the band's height during the prologue */
enum { DOT = 256 };             /* of picture.painting */

/* Waits so many frames. The painting is finer than the original's dots: meanwhile it goes on by a part of `by` in each of them. */
static Progress glide(TitleThread *t, int frames, s32 *way, int by)
{
    enum { BEGIN, GOES_ON };
    static KEEP_HERE Step step;
    static KEEP_HERE int gone;
    static KEEP_HERE s32 from;

    if (!painting_is_there())
        return TitleIntroWait(t, frames);
    if (step_at(&step) == BEGIN) {
        gone = 0;
        from = *way;
        step_to(&step, GOES_ON);
    }
    for (;;) {
        if (TitleIntroWait(t, 1) == WAITING)
            return WAITING;
        *way = from + by * ++gone / frames;
        if (title_intro.broken_off || gone == frames)
            return step_end(&step);
    }
}

/*
 * @routine E0:CE6B TitleIntroBandSet
 * WHAT IT DOES: Shows layer 1 and the sprites only in a band of lines around line 112. Gives its first line.
 * HOW: The original can also do with a band that reaches the screen's edges; the intro's is at most 207 lines high. The painting is cut to the
 * band where it is drawn; no flyer is there before the band is open.
 */
static int TitleIntroBandSet(int height)
{
    enum { CENTRE = 112 };
    int top = (2 * CENTRE - height) / 2;
    int end = (2 * CENTRE + height) / 2;

    if (painting_is_there()) {
        picture.main |= SHOW_1 | SHOW_SPRITES;
        picture.painting.open = height * DOT;
        return top;
    }
    picture.main &= (u8)~(SHOW_1 | SHOW_SPRITES);
    video_lines_same(LINE_MAIN, 0, top, picture.main);
    video_lines_same(LINE_MAIN, top, end - top, picture.main | SHOW_1 | SHOW_SPRITES);
    video_lines_same(LINE_MAIN, end, LINES - end, picture.main);
    return top;
}

/*
 * @routine E0:D2FC TitleIntroBandOpen
 * WHAT IT DOES: Starts the prologue and opens the band to 64 lines, two more every three frames.
 */
Progress TitleIntroBandOpen(TitleThread *t)
{
    enum { BEGIN, OPENS };
    static KEEP_HERE Step step;
    static KEEP_HERE int height;

    if (step_at(&step) == BEGIN) {
        picture.scroll[0].y = TitleSceneryIsWhole() ? 0x3F : 0x2F;
        picture.painting.up = 70 * DOT;         /* as many as TitleIntroScroll() has rests */
        title_intro.text = TitleThreadStart(t, &title_prologue_plan);
        height = 2;
        TitleIntroBandSet(height);
        step_to(&step, OPENS);
    }
    for (;;) {
        if (glide(t, 3, &picture.painting.open, height < OPEN ? 2 * DOT : 0) == WAITING)
            return WAITING;
        height += 2;
        if (title_intro.broken_off || height > OPEN)
            return step_end(&step);
        TitleIntroBandSet(height);
    }
}

/*
 * @routine E0:D348 TitleIntroScroll
 * WHAT IT DOES: Moves the picture slowly to its last place in the band, a line every eight frames.
 */
Progress TitleIntroScroll(TitleThread *t)
{
    enum { MOVE, REST };
    const int LAST_PLACE = TitleSceneryIsWhole() ? -8 : -16;
    static KEEP_HERE Step step;

    for (;;) {
        if (step_at(&step) == MOVE) {
            if (--picture.scroll[0].y == LAST_PLACE)
                return step_end(&step);
            step_to(&step, REST);
        }
        if (glide(t, 8, &picture.painting.up, -DOT) == WAITING)
            return WAITING;
        if (title_intro.broken_off)
            return step_end(&step);
        step_to(&step, MOVE);
    }
}

/*
 * @routine E0:D377 TitleIntroBandWiden
 * WHAT IT DOES: Opens the band from 64 lines to nearly the whole screen, a line more every three frames.
 */
Progress TitleIntroBandWiden(TitleThread *t)
{
    enum { BEGIN, WIDEN, REST };
    const int FIRST_LINE = TitleSceneryIsWhole() ? 8 : 16;
    static KEEP_HERE Step step;
    static KEEP_HERE int height;

    for (;;) {
        switch (step_at(&step)) {
        case BEGIN:
            height = OPEN;
            step_to(&step, WIDEN);
            break;
        case WIDEN:
            if (TitleIntroBandSet(++height) == FIRST_LINE)
                return step_end(&step);
            step_to(&step, REST);
            break;
        case REST:
            if (glide(t, 3, &picture.painting.open, DOT) == WAITING)
                return WAITING;
            if (title_intro.broken_off)
                return step_end(&step);
            step_to(&step, WIDEN);
            break;
        }
    }
}
