/* painting.c: the title's painting, made of its JPEG at the size the window shows it, a pixel for a pixel. */
#include "video/painting.h"

#include <math.h>
#include <stdlib.h>

#include "video/jpeg.h"
#include "video/view.h"

/* made by cmake/pictures.cmake */
extern const unsigned char title_painting[];
extern const unsigned title_painting_bytes;

bool painting_is_there(void) { return title_painting_bytes != 0; }

/* Where it is, in pixels of the shown part of the window. */
typedef struct Place {
    int width, height;          /* of what is shown */
    int x, y, wide, high;       /* the whole painting, at its last place */
} Place;

/* The shape of the painting, and the widest one it is cut to; in a window wider still there is black beside it. */
enum { SHAPE_WIDE = 16, SHAPE_HIGH = 9 };
static const float WIDEST = 2.35f;

static Place place_now(void)
{
    /* what a narrow window has in its middle, for the tree and the heroes to be in it; and how much of what a wide one lacks is above */
    const float MIDDLE = 0.47f, ABOVE = 0.6f;
    enum { DOT_WIDE = 7, DOT_HIGH = 6 };
    const int columns = SCREEN_ACROSS + 2 * view.x, rows = SCREEN_DOWN + 2 * view.y;
    const float shape = view.shape != 0 ? view.shape : (float)(columns * DOT_WIDE) / (float)(rows * DOT_HIGH);
    const nshvc_display window = nshvc_display_info();
    Place p = { .width = window.width, .height = window.height };
    float wide;

    if (p.width <= 0 || p.height <= 0) {        /* there is no window */
        p.width = columns * DOT_WIDE;
        p.height = rows * DOT_HIGH;
    }
    /* as the engine has it (rr_view) */
    const int high = (int)((float)p.width / shape + 0.5f);
    if (high > p.height)
        p.width = (int)((float)p.height * shape + 0.5f);
    else
        p.height = high;

    wide = fmaxf(fminf((float)p.width, WIDEST * (float)p.height), (float)p.height * SHAPE_WIDE / SHAPE_HIGH);
    p.wide = (int)ceilf(wide);
    p.high = (int)ceilf(wide * SHAPE_HIGH / SHAPE_WIDE);
    if (p.wide <= p.width)
        p.x = (p.width - p.wide) / 2;
    else
        p.x = (int)fmaxf(fminf(roundf((float)p.width / 2 - MIDDLE * wide), 0), (float)(p.width - p.wide));
    p.y = (int)roundf((float)(p.height - p.high) * ABOVE);
    return p;
}

/* ---- its size ---- */

/* The engine keeps every image that was made, so there are only these, and a painting takes the upper left part of one. Past the last
   it is shown larger than it is made. */
static const int sizes[] = { 1296, 2064, 3072 };        /* pixels across */
static nshvc_image images[COUNT(sizes)];
static int size_now, wide_now, high_now;                /* which one, and how much of it: 0 for none yet */

static int image_high(int size) { return sizes[size] * SHAPE_HIGH / SHAPE_WIDE + 1; }

/* What each pixel of a row or column is made of: so many dots from `first` on. */
typedef struct Mix { int first, count; float *share; } Mix;

static float curve(float x)     /* Catmull and Rom's */
{
    x = fabsf(x);
    return x < 1 ? (1.5f * x - 2.5f) * x * x + 1 : x < 2 ? ((-0.5f * x + 2.5f) * x - 4) * x + 2 : 0;
}

/* `dots` become `pixels`. NULL: no memory. */
static Mix *make_mixes(float dots, int there, int pixels)
{
    const float each = dots / (float)pixels, reach = fmaxf(each, 1);
    const int most = (int)ceilf(4 * reach) + 1;
    Mix *mixes = malloc((size_t)pixels * (sizeof *mixes + (size_t)most * sizeof(float)));
    float *shares = (float *)(mixes + pixels);

    if (mixes == NULL)
        return NULL;
    for (int i = 0; i < pixels; i++) {
        const float middle = ((float)i + 0.5f) * each - 0.5f;
        const int from = (int)ceilf(middle - 2 * reach), to = (int)floorf(middle + 2 * reach);
        Mix *m = &mixes[i];
        float sum = 0;

        m->share = shares + (size_t)i * (size_t)most;
        m->first = from < 0 ? 0 : from;
        m->count = (to >= there ? there - 1 : to) - m->first + 1;
        for (int k = 0; k < m->count; k++)
            sum += m->share[k] = curve(((float)(m->first + k) - middle) / reach);
        for (int k = 0; k < m->count; k++)
            m->share[k] /= sum;
    }
    return mixes;
}

/* One part of the painting in its new size. */
static float *make_part(const Jpeg *j, int part, int wide, int high)
{
    const int rows = j->part[part].rows, across = j->part[part].across;
    Mix *columns = make_mixes(j->part[part].wide, across, wide), *lines = make_mixes(j->part[part].high, rows, high);
    float *half = malloc((size_t)rows * (size_t)wide * sizeof *half);
    float *whole = calloc((size_t)high * (size_t)wide, sizeof *whole);

    if (columns != NULL && lines != NULL && half != NULL && whole != NULL) {
        for (int y = 0; y < rows; y++)
            for (int x = 0; x < wide; x++) {
                const u8 *from = j->part[part].dots + y * across + columns[x].first;
                float sum = 0;

                for (int k = 0; k < columns[x].count; k++)
                    sum += (float)from[k] * columns[x].share[k];
                half[y * wide + x] = sum;
            }
        for (int y = 0; y < high; y++)
            for (int k = 0; k < lines[y].count; k++) {
                const float *from = half + (lines[y].first + k) * wide, share = lines[y].share[k];
                float *to = whole + y * wide;

                for (int x = 0; x < wide; x++)
                    to[x] += from[x] * share;
            }
    } else {
        free(whole);
        whole = NULL;
    }
    free(columns);
    free(lines);
    free(half);
    return whole;
}

static u32 in_byte(float value) { return value < 0 ? 0 : value > 255 ? 255 : (u32)(value + 0.5f); }

static void make_image(int size, int wide, int high)
{
    const int across = sizes[size], down = image_high(size);
    u32 *pixels = calloc((size_t)across * (size_t)down, sizeof *pixels);
    float *part[JPEG_PARTS] = { 0 };
    Jpeg j;

    if (pixels != NULL && jpeg_read(&j, title_painting, title_painting_bytes)) {
        for (int p = 0; p < JPEG_PARTS; p++)
            part[p] = make_part(&j, p, wide, high);
        jpeg_free(&j);
    }
    if (part[0] != NULL && part[1] != NULL && part[2] != NULL) {
        for (int y = 0; y < high; y++)
            for (int x = 0; x < wide; x++) {
                const int at = y * wide + x;
                const float light = part[0][at], blue = part[1][at] - 128, red = part[2][at] - 128;

                pixels[y * across + x] = 0xFF000000 | in_byte(light + 1.402f * red) << 16
                    | in_byte(light - 0.344136f * blue - 0.714136f * red) << 8 | in_byte(light + 1.772f * blue);
            }
        if (images[size].id == 0)
            images[size] = nshvc_image_create((u32)across, (u32)down, NSHVC_IMAGE_RGBA);
        nshvc_image_write(images[size], pixels);
    }
    for (int p = 0; p < JPEG_PARTS; p++)
        free(part[p]);
    free(pixels);
}

static void prepare(const Place *p)
{
    int size = 0, wide = p->wide, high = p->high;

    while (size < COUNT(sizes) - 1 && wide > sizes[size])
        size++;
    if (wide > sizes[size]) {
        wide = sizes[size];
        high = wide * SHAPE_HIGH / SHAPE_WIDE;
    }
    if (wide == wide_now && high == high_now)
        return;
    make_image(size, wide, high);
    size_now = size;
    wide_now = wide;
    high_now = high;
}

void painting_prepare(void)
{
    if (painting_is_there()) {
        const Place p = place_now();

        prepare(&p);
    }
}

/* ---- the picture ---- */

/* The band is as high as the original's up to 64 lines, and when that one is open, at 207, this one is all of the window. */
static float band_half(float open, float rows)
{
    enum { NARROW = 64, WHOLE = 207 };

    return open <= NARROW ? open / 2 : NARROW / 2 + (open - NARROW) * (rows - NARROW) / 2 / (WHOLE - NARROW);
}

nshvc_draw_list painting_lay(s32 open, s32 up)
{
    enum { DOT = 256 };
    static nshvc_draw_list list;
    const Place p = place_now();
    const float rows = SCREEN_DOWN + 2 * view.y, line = (float)p.height / rows;
    const float half = band_half((float)open / DOT, rows) * line, middle = (float)p.height / 2;
    const float x = (float)p.x, y = (float)p.y - roundf((float)up / DOT * line);
    const float left = fmaxf(x, 0), right = fminf(x + (float)p.wide, (float)p.width);
    const float top = fmaxf(roundf(middle - half), 0), bottom = fminf(roundf(middle + half), (float)p.height);
    const float u = (float)wide_now / (float)p.wide, v = (float)high_now / (float)p.high;
    const nshvc_material material = { .image = images[size_now] };
    nshvc_vertex corner[4];

    if (list.id == 0)
        list = nshvc_draw_list_create();
    nshvc_draw_list_clear(list, (u32)p.width, (u32)p.height);
    if (material.image.id == 0 || bottom <= top)
        return list;
    for (int i = 0; i < 4; i++) {
        const float at_x = i & 1 ? right : left, at_y = i & 2 ? bottom : top;

        corner[i] = (nshvc_vertex){ .x = at_x, .y = at_y, .u = (at_x - x) * u, .v = (at_y - y) * v, .colour = 0xFFFFFFFF };
    }
    nshvc_draw_tris(list, (const nshvc_vertex[6]){ corner[0], corner[1], corner[2], corner[2], corner[1], corner[3] }, 6, &material);
    return list;
}
