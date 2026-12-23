/* canvas.c: windows and letters like the game's own, and the sheet they are on over its picture. */
#include "pause/canvas.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "menu/ring.h"
#include "menu/window_background.h"
#include "pause/letters.h"
#include "system/state.h"

enum { ROWS = 8, FLIP_X = 0x4000, FLIP_Y = 0x8000 };

/* From the console's 15 bits. */
u32 canvas_colour(u16 bgr)
{
    u32 whole = 0xFF;

    for (int part = 0; part < 3; part++) {
        u32 value = bgr >> part * 5 & 0x1F;

        whole = whole << 8 | value << 3 | value >> 2;
    }
    return whole;
}

u32 canvas_grey(u32 colour)
{
    u32 light = ((colour >> 16 & 0xFF) * 77 + (colour >> 8 & 0xFF) * 150 + (colour & 0xFF) * 29) >> 8;

    return (colour & 0xFF000000) | (light * 3 / 4) * 0x010101;
}

void canvas_clear(Canvas *c) { memset(c, 0, sizeof *c); }

static void put_half(Canvas *c, int column, int y, u32 colour)
{
    if (column >= 0 && column < SCREEN_ACROSS * 2 && y >= 0 && y < SCREEN_DOWN)
        c->dot[y][column] = colour;
}

void canvas_dot(Canvas *c, int x, int y, u32 colour)
{
    put_half(c, x * 2, y, colour);
    put_half(c, x * 2 + 1, y, colour);
}

/* ---- the windows ---- */

/* A tile of 4 colours; its colour 0 leaves what is there. */
static void put_tile(Canvas *c, int x, int y, const u8 tile[16], u16 flips, const u32 colours[3])
{
    for (int row = 0; row < ROWS; row++) {
        const u8 *planes = tile + (flips & FLIP_Y ? ROWS - 1 - row : row) * 2;

        for (int column = 0; column < ROWS; column++) {
            int bit = flips & FLIP_X ? column : ROWS - 1 - column;
            int dot = (planes[0] >> bit & 1) | (planes[1] >> bit & 1) << 1;

            if (dot != 0)
                canvas_dot(c, x + column, y + row, colours[dot - 1]);
        }
    }
}

/* The tile a word of the skin's frame lists stands for. */
static void put_frame(Canvas *c, int x, int y, u16 word, const u32 colours[3])
{
    enum { SKIN_TILES = 8, TILE_BYTES = 16 };

    put_tile(c, x, y, data.skin_frame_tiles + (g.window_skin * SKIN_TILES + (word & 7)) * TILE_BYTES, word & (FLIP_X | FLIP_Y), colours);
}

static void frame_colours(u32 colours[3], bool lit)
{
    enum { LIT = 8 };                           /* the palette of data.menu_colors for a choice */
    const u16le *own = &data.window_palettes[data.skin_background_palette[g.window_skin] * 3];

    for (int i = 0; i < 3; i++)
        colours[i] = canvas_colour(lit ? data.menu_colors[LIT * 3 + i] : own[i]);
}

/* The players' own; the skin's as the game has it until the game has set them, which it does behind the logos. */
u16 canvas_main_colour(void)
{
    enum { MAIN_COLOUR = 1 };

    for (int skin = 0; skin < COUNT(g.skin_main_colour); skin++)
        if (g.skin_main_colour[skin] != 0)
            return g.skin_main_colour[g.window_skin];
    return data.window_palettes[data.skin_frame_palette[g.window_skin] * 3 + MAIN_COLOUR];
}

static void put_inside(Canvas *c, Area window, bool full)
{
    enum { INTO_FRAME = 1 };
    const u8 *pattern = WindowFindPattern();
    const u32 colours[3] = { canvas_colour(0), canvas_colour(canvas_main_colour()), canvas_colour(0x7FFF) };
    Area inside = { window.x + WINDOW_CELL, window.y + WINDOW_CELL, window.w - 2 * WINDOW_CELL, window.h - 2 * WINDOW_CELL };

    if (full)
        for (int y = inside.y - INTO_FRAME; y < inside.y + inside.h + INTO_FRAME; y++)
            for (int x = inside.x - INTO_FRAME; x < inside.x + inside.w + INTO_FRAME; x++)
                canvas_dot(c, x, y, colours[1]);
    else
        for (int y = 0; y < inside.h; y += ROWS)
            for (int x = 0; x < inside.w; x += ROWS)
                put_tile(c, inside.x + x, inside.y + y, pattern, 0, colours);
}

/* The upper edge's list has its left half, and the right one is the same backwards; the sides' list goes from the middle outwards. */
void canvas_window(Canvas *c, Area window, bool lit, bool full)
{
    enum { EDGE_WORDS = 15, SIDE_WORDS = 4 };
    const u16le *edge = data.skin_frame_row + g.window_skin * EDGE_WORDS;
    const u16le *side = data.skin_frame_side + g.window_skin * SIDE_WORDS;
    int columns = window.w / WINDOW_CELL, rows = window.h / WINDOW_CELL - 2;
    int right = window.x + window.w - WINDOW_CELL, bottom = window.y + window.h - WINDOW_CELL;
    u32 colours[3];

    frame_colours(colours, lit);
    put_inside(c, window, full);
    for (int i = 0; i < columns; i++) {
        bool in_left_half = i < (columns + 1) / 2;
        int in = in_left_half ? i : columns - 1 - i;
        u16 word = edge[in < EDGE_WORDS ? in : EDGE_WORDS - 1] ^ (in_left_half ? 0 : FLIP_X);

        put_frame(c, window.x + i * WINDOW_CELL, window.y, word, colours);
        put_frame(c, window.x + i * WINDOW_CELL, bottom, word ^ FLIP_Y, colours);
    }
    for (int i = 0; i < rows; i++) {
        bool in_upper_half = i < rows / 2;
        int out = in_upper_half ? rows / 2 - 1 - i : i - rows / 2;
        u16 word = side[out < SIDE_WORDS ? out : SIDE_WORDS - 1] ^ (in_upper_half ? 0 : FLIP_Y);
        int y = window.y + (i + 1) * WINDOW_CELL;

        put_frame(c, window.x, y, word, colours);
        put_frame(c, right, y, word ^ FLIP_X, colours);
    }
}

void canvas_corners(Canvas *c, Area round)
{
    enum { CORNER = 1, PALETTE = 8 };
    const u8 *tile = (const u8 *)&data.small_cursor_tiles[CORNER * ROWS];
    int right = round.x + round.w - ROWS, bottom = round.y + round.h - ROWS;
    u32 colours[3];

    for (int i = 0; i < 3; i++)
        colours[i] = canvas_colour(data.menu_colors[PALETTE * 3 + i]);
    put_tile(c, round.x, round.y, tile, FLIP_Y, colours);
    put_tile(c, right, round.y, tile, FLIP_X | FLIP_Y, colours);
    put_tile(c, round.x, bottom, tile, 0, colours);
    put_tile(c, right, bottom, tile, FLIP_X, colours);
}

void canvas_page(Canvas *c, Area window, const char *heading)
{
    enum { LINE = 16, RULE = 18, GREY = 0x4210 };

    canvas_window(c, window, false, true);
    canvas_text_centred(c, heading, (Area){ window.x, window.y + WINDOW_CELL, window.w, LINE }, INK_YELLOW);
    for (int x = window.x + 2 * WINDOW_CELL; x < window.x + window.w - 2 * WINDOW_CELL; x++) {
        canvas_dot(c, x, window.y + WINDOW_CELL + RULE, canvas_colour(GREY));
        canvas_dot(c, x, window.y + WINDOW_CELL + RULE + 1, canvas_colour(0));
    }
}

/* ---- the heroes ---- */

/* A sprite's tile of 16 colours, with the colours from 1 on. */
void canvas_sprite_tile(Canvas *c, int x, int y, const u8 tile[32], u16 flips, const u16le *colours)
{
    enum { UPPER_PLANES = 16 };

    for (int row = 0; row < ROWS; row++) {
        const u8 *planes = tile + (flips & FLIP_Y ? ROWS - 1 - row : row) * 2;

        for (int column = 0; column < ROWS; column++) {
            int bit = flips & FLIP_X ? column : ROWS - 1 - column;
            int dot = (planes[0] >> bit & 1) | (planes[1] >> bit & 1) << 1 | (planes[UPPER_PLANES] >> bit & 1) << 2
                | (planes[UPPER_PLANES + 1] >> bit & 1) << 3;

            if (dot != 0)
                canvas_dot(c, x + column, y + row, canvas_colour(colours[dot - 1]));
        }
    }
}

/* As MenuDrawFigure (menu/menu_portrait.c): two tiles across and four down, and for the third hero that twice, without its lowest row. */
void canvas_hero(Canvas *c, int hero, int x, int y)
{
    enum { FIGURE_TILES = 8, ACROSS = 2, THIRD_HERO = 2, THIRD_ROWS_USED = 6, TILE = 0x1FF, FIRST_TILE = 48, FIRST_COLOURS = 128, COLOURS = 15 };
    const u8 (*const tiles[HEROES])[32] = { data.menu_hero_1_tiles, data.menu_hero_2_tiles, data.menu_hero_3_tiles };
    const u16le *looks = &data.menu_figure_tiles[hero * FIGURE_TILES];
    const u16le *colours = &data.object_colour_sets[(FIRST_COLOURS + hero) * COLOURS];

    for (int half = 0; half < (hero == THIRD_HERO ? 2 : 1); half++, looks += FIGURE_TILES, x += ACROSS * ROWS) {
        for (int i = 0; i < (hero == THIRD_HERO ? THIRD_ROWS_USED : FIGURE_TILES); i++) {
            int tile = (looks[i] & TILE) - FIRST_TILE - hero * FIGURE_TILES;

            canvas_sprite_tile(c, x + i % ACROSS * ROWS, y + i / ACROSS * ROWS, tiles[hero][tile & (FIGURE_TILES - 1)], looks[i], colours);
        }
    }
}

/* ---- the pictures of the ring and of the line with the points: two tiles by two, the upper ones first ---- */

enum { PICTURE = 16 };

static void put_colour(Canvas *c, int x, int y, u16 colour, bool grey)
{
    const u32 dot = canvas_colour(colour);

    canvas_dot(c, x, y, grey ? canvas_grey(dot) : dot);
}

/* Three planes, whose colour 7 is clear. Of the spells that have two pictures the first. */
void canvas_icon(Canvas *c, int number, int x, int y, bool grey)
{
    enum { TILE_BYTES = 24, CLEAR = 7, COLOURS = 5, TILES = 4, TWO_PICTURES = 0x80 };
    const RingIcon icon = data.ring_icons[number];
    const int first = (number < ICONS_ELEMENTS ? icon.picture & ~TWO_PICTURES : icon.picture) * TILES;
    const u16le *colours = &data.ring_icon_colors[icon.colours * COLOURS];

    for (int i = 0; i < PICTURE * PICTURE; i++) {
        const int across = i % PICTURE, down = i / PICTURE, bit = ROWS - 1 - across % ROWS;
        const u8 *planes = &data.ring_icon_pictures[(first + down / ROWS * 2 + across / ROWS) * TILE_BYTES + down % ROWS * 3];
        const int colour = (planes[0] >> bit & 1) | (planes[1] >> bit & 1) << 1 | (planes[2] >> bit & 1) << 2;

        if (colour != CLEAR)
            put_colour(c, x + across, y + down, colours[colour], grey);
    }
}

/* Four planes, the first two of a tile's eight lines before the other two. */
void canvas_face(Canvas *c, const u8 *tiles, const u16 colours[15], int x, int y, bool grey)
{
    enum { TILE_BYTES = 32, OTHER_PLANES = 16 };

    for (int i = 0; i < PICTURE * PICTURE; i++) {
        const int across = i % PICTURE, down = i / PICTURE, bit = ROWS - 1 - across % ROWS;
        const u8 *planes = &tiles[(down / ROWS * 2 + across / ROWS) * TILE_BYTES + down % ROWS * 2];
        const int colour = (planes[0] >> bit & 1) | (planes[1] >> bit & 1) << 1 | (planes[OTHER_PLANES] >> bit & 1) << 2
            | (planes[OTHER_PLANES + 1] >> bit & 1) << 3;

        if (colour != 0)
            put_colour(c, x + across, y + down, colours[colour - 1], grey);
    }
}

/* ---- the letters ---- */

static int half_dots(const char *s)
{
    u16 rows[LETTER_DOWN];
    int all = 0, step;

    while (letter_next(&s, rows, &step))
        all += step;
    return all;
}

int text_width(const char *s) { return (half_dots(s) + 1) / 2; }

/* The letter's dots, or with `edge` the black ones beside them. */
static void put_letter(Canvas *c, const u16 rows[LETTER_DOWN], int column, int y, bool edge, u32 colour)
{
    static const struct { int across, down; } beside[] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };

    for (int row = 0; row < LETTER_DOWN; row++) {
        for (int i = 0; i < LETTER_ACROSS; i++) {
            if (!(rows[row] >> (LETTER_ACROSS - 1 - i) & 1))
                continue;
            if (!edge)
                put_half(c, column + i, y + row, colour);
            for (int b = 0; b < COUNT(beside) && edge; b++)
                put_half(c, column + i + beside[b].across, y + row + beside[b].down, colour);
        }
    }
}

/* All edges first, for a letter's own dots may stand where the next one's edge does. */
static void put_text(Canvas *c, const char *s, int column, int y, int right, Ink ink)
{
    enum { ABOVE = 2, GREY = 0 * 3 + 2, YELLOW = 5 * 3 + 2 };   /* of data.menu_colors */
    const u32 colours[] = {
        [INK_WHITE] = canvas_colour(0x7FFF), [INK_GREY] = canvas_colour(data.menu_colors[GREY]),
        [INK_YELLOW] = canvas_colour(data.menu_colors[YELLOW]), [INK_BLUE] = canvas_colour(0x7ECC)
    };
    u16 rows[LETTER_DOWN];

    for (int pass = 0; pass < 2; pass++) {
        const char *at = s;
        int step;

        for (int x = column; letter_next(&at, rows, &step) && x + step <= right; x += step)
            put_letter(c, rows, x, y + ABOVE, pass == 0, pass == 0 ? canvas_colour(0) : colours[ink]);
    }
}

void canvas_text(Canvas *c, const char *s, int x, int y, int right, Ink ink) { put_text(c, s, x * 2, y, right * 2, ink); }

void canvas_text_centred(Canvas *c, const char *s, Area line, Ink ink)
{
    put_text(c, s, line.x * 2 + (line.w * 2 - half_dots(s)) / 2, line.y, (line.x + line.w) * 2, ink);
}

/* ---- over the picture ---- */

/* Where the original's screen is in the window, and how large a dot of it: the engine shows the picture as large as it goes, in its shape,
   in the middle. */
typedef struct InWindow { float x, y, across, down; } InWindow;

static bool screen_in_window(InWindow *p)
{
    enum { DOT_WIDE = 7, DOT_HIGH = 6 };        /* 256 by 224 dots are 4:3 */
    nshvc_display window = nshvc_display_info();
    int columns = SCREEN_ACROSS + 2 * view.x, rows = SCREEN_DOWN + 2 * view.y;
    float shape = view.shape != 0 ? view.shape : (float)(columns * DOT_WIDE) / (float)(rows * DOT_HIGH);
    float high = fminf((float)window.height, (float)window.width / shape), wide = high * shape;

    if (window.width <= 0 || window.height <= 0)
        return false;
    p->across = wide / (float)columns;
    p->down = high / (float)rows;
    p->x = ((float)window.width - wide) / 2 + (float)view.x * p->across;
    p->y = ((float)window.height - high) / 2 + (float)view.y * p->down;
    return true;
}

void place_on_screen(float x, float y, int *screen_x, int *screen_y)
{
    InWindow p;

    *screen_x = *screen_y = -1;
    if (!screen_in_window(&p))
        return;
    *screen_x = (int)floorf((x - p.x) / p.across);
    *screen_y = (int)floorf((y - p.y) / p.down);
}

bool place_in_window(float screen_x, float screen_y, float *x, float *y)
{
    InWindow p;

    if (!screen_in_window(&p))
        return false;
    *x = p.x + screen_x * p.across;
    *y = p.y + screen_y * p.down;
    return true;
}

/* How often a dot is repeated downwards: until it is no smaller than in the window, so that the engine's smoothing takes less than a pixel
   at its edge. */
static int scale_for_window(void)
{
    InWindow p;

    if (!screen_in_window(&p))
        return 1;
    return (int)fminf(fmaxf(ceilf(p.down), 1), SHEET_SCALES);
}

/* And across, where the canvas has two columns for a dot, and a dot is wider than high. */
static int scale_across(int scale) { return (scale * 7 + 11) / 12; }

bool sheet_fits(const Sheet *s) { return s->scale == scale_for_window(); }

/* The upper left part of a canvas, as large as the window asks for. */
static void take_image(nshvc_image *image, const Canvas *c, int w, int h, int scale)
{
    int across = scale_across(scale), width = w * 2 * across, height = h * scale;
    u32 *dots = malloc((size_t)width * (size_t)height * sizeof *dots);

    if (dots == NULL)
        return;
    for (int y = 0; y < height; y++) {
        u32 *row = dots + (size_t)y * (size_t)width;

        if (y % scale != 0)
            memcpy(row, row - width, (size_t)width * sizeof *row);
        else
            for (int x = 0; x < width; x++)
                row[x] = c->dot[y / scale][x / across];
    }
    if (image->id == 0)
        *image = nshvc_image_create((u32)width, (u32)height, NSHVC_IMAGE_RGBA);
    nshvc_image_write(*image, dots);
    free(dots);
}

void sheet_take(Sheet *s, const Canvas *c)
{
    s->scale = scale_for_window();
    take_image(&s->images[s->scale - 1], c, SCREEN_ACROSS, SCREEN_DOWN, s->scale);
}

bool patch_fits(const Patch *p) { return p->scale == scale_for_window(); }

void patch_take(Patch *p, const Canvas *c, int w, int h)
{
    p->scale = scale_for_window();
    p->w = w;
    p->h = h;
    take_image(&p->images[p->scale - 1], c, w, h, p->scale);
}

void patch_lay(const Patch *s, u32 overlay, int x, int y)
{
    InWindow p;

    if (s->scale == 0 || !screen_in_window(&p))
        return;

    float left = p.x + (float)x * p.across, top = p.y + (float)y * p.down;
    float right = left + (float)s->w * p.across, bottom = top + (float)s->h * p.down;

    nshvc_overlay_set(overlay, s->images[s->scale - 1], (const float[6]){ left, top, right, top, left, bottom }, 1);
}

void sheet_lay(const Sheet *s, u32 overlay)
{
    InWindow p;

    if (s->scale == 0 || !screen_in_window(&p))
        return;

    float right = p.x + SCREEN_ACROSS * p.across, bottom = p.y + SCREEN_DOWN * p.down;

    nshvc_overlay_set(overlay, s->images[s->scale - 1], (const float[6]){ p.x, p.y, right, p.y, p.x, bottom }, 1);
}

void sheet_lift(u32 overlay) { nshvc_overlay_set(overlay, (nshvc_image){ 0 }, NULL, 0); }
