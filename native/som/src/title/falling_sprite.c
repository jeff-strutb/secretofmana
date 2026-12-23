/* A star that falls down and to the left, growing and shrinking: a thread the sky starts now and then. */
#include "title/sky.h"

/* It grows a tile a frame up to PHASE_HOLD, keeps its size for a while, and shrinks again to the end. */
enum { PHASE_HOLD = 7, PHASE_END = 15 };

typedef struct Faller {
    TitleSprite *sprite;
    int phase;
    int hold;                   /* frames at its full size that are left */
} Faller;

static KEEP_HERE Faller fallers[TITLE_THREADS];   /* by the thread's number */

/*
 * @routine E0:B342 TitleFallerInit
 * WHAT IT DOES: Makes the star at a chance place: one of the 48 lines from 56 on and one of the 112 columns from 128 on. It
 * keeps its full size for 1 to 16 frames.
 */
static void TitleFallerInit(Faller *f)
{
    enum { KIND = 0x0B, FIRST_TILE = 32 };
    TitleSprite *s = TitleSpriteTake(KIND);

    s->palette = 0;
    s->flip_x = false;
    s->flip_y = false;
    s->y = (s16)(TitleRandomBelow(48) + 56);
    s->x = (s16)(TitleRandomBelow(112) + 128);
    s->tile = FIRST_TILE;
    f->sprite = s;
    f->phase = 0;
    f->hold = TitleRandomBelow(16) + 1;
}

/*
 * @routine E0:B3D3 TitleFallerStep
 * WHAT IT DOES: One frame of the falling star: it falls while it grows and keeps its size, and stands still while it
 * shrinks.
 */
static void TitleFallerStep(Faller *f)
{
    TitleSprite *s = f->sprite;

    if (f->phase > PHASE_HOLD) {
        f->phase++;
        s->tile--;
        return;
    }
    s->y++;
    s->x--;
    if (f->phase < PHASE_HOLD) {
        f->phase++;
        s->tile++;
    } else if (--f->hold == 0) {
        f->phase++;
    }
}

/*
 * @routine E0:B312 TitleFallerThread
 * @routine E0:B3A8 TitleFallerFall
 * @routine E0:B416 TitleFallerGive
 * WHAT IT DOES: The thread of one falling star: makes it, lets it fall, gives it back.
 */
static Progress TitleFallerThread(TitleThread *t)
{
    enum { BEGIN, FALL };
    Faller *f = &fallers[t->number];

    if (step_at(&t->step) == BEGIN) {
        TitleFallerInit(f);
        TitleSpriteDraw(f->sprite);
        step_to(&t->step, FALL);
    }
    for (;;) {
        if (TitleThreadWait(t, 1) == WAITING)
            return WAITING;
        TitleFallerStep(f);
        if (f->phase >= PHASE_END) {
            TitleSpriteGive(f->sprite);
            return step_end(&t->step);
        }
        TitleSpriteDraw(f->sprite);
    }
}
const TitlePlan title_faller_plan = { TitleFallerThread, NULL, 0x80 };
