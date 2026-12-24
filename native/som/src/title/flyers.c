/* The intro's flyers: each is a thread that moves nine sprites over the scenery, right to left. */
#include "title/intro.h"

#include "data/data.h"
#include "video/view.h"

typedef struct Flyer {
    s32 x, y;                   /* in 256ths of a dot */
    int speed_x, speed_y;       /* the same, a step */
    int frame;                  /* 0 to 9 */
    int steps;
    bool made;                  /* it has taken its sprites */
    TitleSprite *sprites[FLYER_SPRITES];        /* NULL where none was free */
} Flyer;

static KEEP_HERE Flyer flyers[TITLE_THREADS];     /* by the thread's number */

enum { WIDTH = 40 };

/* The painting fills a wide window, and they cross all of it, in the same time: TitleIntroStartSprites() counts on that. */
static int beside(void) { return painting_is_there() ? view.x : 0; }

/*
 * @routine E0:9793 TitleFlyerDraw
 * WHAT IT DOES: Puts a flyer's nine sprites where its place and its frame want them.
 */
static void TitleFlyerDraw(const Flyer *f)
{
    const TitlePiece *shape = title_tables()->flyer_shapes[f->frame];

    for (int i = 0; i < FLYER_SPRITES; i++) {
        TitleSprite *s = f->sprites[i];

        if (s != NULL) {
            s->x = (s16)((f->x >> 8) + shape[i].right);
            s->y = (s16)((f->y >> 8) + shape[i].down);
            s->flip_x = shape[i].flip_x;
            s->flip_y = shape[i].flip_y;
        }
        TitleSpriteDraw(s);
    }
}

/*
 * @routine E0:97EF TitleFlyerGiveSprites
 */
static void TitleFlyerGiveSprites(const Flyer *f)
{
    for (int i = 0; i < FLYER_SPRITES; i++)
        TitleSpriteGive(f->sprites[i]);
}

/*
 * @routine E0:9808 TitleFlyerInit
 * WHAT IT DOES: Makes a flyer: takes its nine sprites and lets chance choose its place and speed.
 * HOW: The sprites are taken from the last to the first. It starts at the right edge, 64 lines from line 32 on (over the
 * whole picture 96 from line 64 on), flies left by 2 to 4 dots a step and rises by up to half a dot.
 */
static void TitleFlyerInit(Flyer *f)
{
    enum { KIND = 1, PALETTE = 7, RIGHT_EDGE = 256 };

    for (int i = FLYER_SPRITES - 1; i >= 0; i--) {
        TitleSprite *s = TitleSpriteTake(KIND);

        if (s != NULL) {
            s->tile = (u16)i;
            s->palette = PALETTE;
        }
        f->sprites[i] = s;
    }
    f->made = true;
    f->frame = 0;
    f->steps = 0;
    f->speed_y = (TitleRandomBelow(128) | 128) - 256;
    f->speed_x = TitleRandomBelow(256);
    f->speed_x += TitleRandomBelow(2) * 256 - 1024;
    f->y = (TitleRandomBelow(TitleSceneryIsWhole() ? 96 : 64) + (TitleSceneryIsWhole() ? 64 : 32)) * 256;
    f->x = (RIGHT_EDGE + beside()) * 256;
    f->speed_x = f->speed_x * (RIGHT_EDGE + WIDTH + 2 * beside()) / (RIGHT_EDGE + WIDTH);
}

/*
 * @routine E0:9875 TitleFlyerStep
 * WHAT IT DOES: Draws a flyer and moves it on by a step.
 */
static void TitleFlyerStep(Flyer *f)
{
    TitleFlyerDraw(f);
    f->y += f->speed_y;
    f->x += f->speed_x;
}

/*
 * @routine E0:98AF TitleFlyerThread
 * WHAT IT DOES: The thread of one flyer: waits up to 255 frames, flies across the screen, and says that it is done.
 * HOW: A step every second frame, and the next of ten frames every fourth step, until it is 40 dots out on the left.
 */
static Progress TitleFlyerThread(TitleThread *t)
{
    enum { BEGIN, LATER, FLY };
    enum { STEPS_A_FRAME = 4 };
    static KEEP_HERE int delay[TITLE_THREADS];
    Flyer *f = &flyers[t->number];

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            f->made = false;
            delay[t->number] = TitleRandomBelow(256);
            step_to(&t->step, LATER);
            break;
        case LATER:
            if (TitleThreadWait(t, delay[t->number]) == WAITING)
                return WAITING;
            TitleFlyerInit(f);
            TitleFlyerStep(f);
            step_to(&t->step, FLY);
            break;
        case FLY:
            if (TitleThreadWait(t, 2) == WAITING)
                return WAITING;
            if (++f->steps % STEPS_A_FRAME == 0)
                f->frame = f->frame + 1 < FLYER_FRAMES ? f->frame + 1 : 0;
            if ((f->x >> 8) + WIDTH + beside() < 0) {
                TitleFlyerGiveSprites(f);
                TitleMessageSend(t, t->parent, TITLE_EMPTY);
                return step_end(&t->step);
            }
            TitleFlyerStep(f);
            break;
        }
    }
}

/*
 * @routine E0:990D TitleFlyerThreadEnd
 * WHAT IT DOES: What a flyer's thread does when it is ended: gives its nine sprites back.
 * HOW: One that was still waiting to start has none. The original gives back whatever its memory holds then; that happens
 * only when all flyers are ended together, and no sprite is shown after that.
 */
static Progress TitleFlyerThreadEnd(TitleThread *t)
{
    const Flyer *f = &flyers[t->number];

    if (f->made)
        TitleFlyerGiveSprites(f);
    return DONE;
}
const TitlePlan title_flyer_plan = { TitleFlyerThread, TitleFlyerThreadEnd, 0x80 };
