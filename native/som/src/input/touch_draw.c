/* touch_draw.c: the picture of the controls on the glass: discs and bars that the game shows through, with the game's own letters. */
#include "input/touch.h"

#include <math.h>
#include <stdlib.h>

#include "nshvc/nshvc.h"
#include "pause/letters.h"
#include "pause/pause.h"

/* An image's dots for each point; the largest is 120 points wide. */
enum { FINE = 3 };

typedef struct Picture { int w, h; u32 *dots; } Picture;

static void put(const Picture *p, int x, int y, u32 grey, float alpha)
{
    if (x >= 0 && x < p->w && y >= 0 && y < p->h)
        p->dots[y * p->w + x] = (u32)(alpha * 255 + 0.5f) << 24 | grey * 0x010101;
}

/* How far a place is outside of a bar with round ends that fills the picture; less than 0: inside. */
static float outside(const Picture *p, int x, int y)
{
    const float half_w = (float)p->w / 2, half_h = (float)p->h / 2, round = fminf(half_w, half_h);
    const float across = fmaxf(fabsf((float)x + 0.5f - half_w) - (half_w - round), 0);
    const float down = fmaxf(fabsf((float)y + 0.5f - half_h) - (half_h - round), 0);

    return hypotf(across, down) - round;
}

/* A light rim round a dark pane, or a light pane. */
static void draw_pane(const Picture *p, bool light)
{
    const float rim = 2 * FINE;

    for (int y = 0; y < p->h; y++) {
        for (int x = 0; x < p->w; x++) {
            const float in = -outside(p, x, y) - 0.5f;          /* how deep, in dots */
            const float cover = fminf(fmaxf(in + 0.5f, 0), 1), of_rim = fminf(fmaxf(rim - in, 0), 1);

            if (light)
                put(p, x, y, 0xFF, cover * (0.45f + 0.3f * of_rim));
            else
                put(p, x, y, (u32)(255 * of_rim), cover * (0.4f + 0.4f * of_rim));
        }
    }
}

/* A letter's columns are half as wide as its rows are high. */
static void draw_word(const Picture *p, const char *word, int high)
{
    enum { MOST = 8 };
    u16 rows[LETTER_DOWN];
    const float dot_down = (float)high / LETTER_DOWN, dot_across = dot_down * (JP ? 0.7f : 0.9f);
    int wide = 0, first_row = LETTER_DOWN, last_row = 0, step, left = 0;

    for (const char *s = word; letter_next(&s, rows, &step);) {
        wide += step;
        for (int row = 0; row < LETTER_DOWN; row++) {
            if (rows[row] == 0)
                continue;
            first_row = row < first_row ? row : first_row;
            last_row = row > last_row ? row : last_row;
        }
    }
    const float x0 = ((float)p->w - (float)(wide - 1) * dot_across) / 2;
    const float y0 = ((float)p->h - (float)(last_row + first_row + 1) * dot_down) / 2;

    for (const char *s = word; letter_next(&s, rows, &step); left += step)
        for (int y = 0; y < p->h; y++)
            for (int x = 0; x < p->w; x++) {
                const int column = (int)floorf(((float)x + 0.5f - x0) / dot_across) - left, row = (int)floorf(((float)y + 0.5f - y0) / dot_down);

                if (column >= 0 && column < LETTER_ACROSS && row >= 0 && row < LETTER_DOWN && rows[row] >> (LETTER_ACROSS - 1 - column) & 1)
                    put(p, x, y, 0xFF, 1);
            }
}

/* Two bars. */
static void draw_pause_sign(const Picture *p)
{
    enum { HALF_HIGH = 7 * FINE, FROM = 2 * FINE, TO = 5 * FINE };

    for (int y = -HALF_HIGH; y < HALF_HIGH; y++)
        for (int x = FROM; x < TO; x++) {
            put(p, p->w / 2 + x, p->h / 2 + y, 0xFF, 1);
            put(p, p->w / 2 - 1 - x, p->h / 2 + y, 0xFF, 1);
        }
}

static nshvc_image make(TouchPiece piece, const TouchPlace *at, float point)
{
    static const char *const words[TOUCH_PIECES] = {
        [TOUCH_A] = "A", [TOUCH_B] = "B", [TOUCH_X] = "X", [TOUCH_Y] = "Y", [TOUCH_L] = "L", [TOUCH_R] = "R",
        [TOUCH_SELECT] = "SELECT", [TOUCH_START] = "START"
    };
    Picture p = { (int)lroundf(at->w / point) * 2 * FINE, (int)lroundf(at->h / point) * 2 * FINE, NULL };
    nshvc_image image;

    p.dots = calloc((size_t)p.w * (size_t)p.h, sizeof *p.dots);
    if (p.dots == NULL)
        return (nshvc_image){ 0 };
    draw_pane(&p, piece == TOUCH_KNOB);
    if (words[piece] != NULL)
        draw_word(&p, words[piece], (piece <= TOUCH_Y ? 32 : piece <= TOUCH_R ? 24 : 15) * FINE);
    if (piece == TOUCH_PAUSE)
        draw_pause_sign(&p);
    image = nshvc_image_create((u32)p.w, (u32)p.h, NSHVC_IMAGE_RGBA);
    nshvc_image_write(image, p.dots);
    free(p.dots);
    return image;
}

void touch_draw(bool hidden)
{
    static nshvc_image images[TOUCH_PIECES];
    TouchLayout l;

    if (hidden || !touch_shown() || nshvc_display_info().width <= 0) {
        for (u32 piece = 0; piece < TOUCH_PIECES; piece++)
            nshvc_overlay_set(OVERLAY_TOUCH + piece, (nshvc_image){ 0 }, NULL, 0);
        return;
    }
    l = touch_layout();
    for (TouchPiece piece = 0; piece < TOUCH_PIECES; piece++) {
        const TouchPlace at = l.piece[piece];

        if (images[piece].id == 0)
            images[piece] = make(piece, &at, l.point);
        nshvc_overlay_set(OVERLAY_TOUCH + piece, images[piece],
                          (const float[6]){ at.x - at.w, at.y - at.h, at.x + at.w, at.y - at.h, at.x - at.w, at.y + at.h },
                          touch_presses(piece) ? 1 : 0.55f);
    }
}
