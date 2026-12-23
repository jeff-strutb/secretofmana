/* status_line.c: see status_line.h. */
#include "plus/status_line.h"

#include "data/data.h"
#include "engine/weapon_charge.h"
#include "plus/plus.h"
#include "video/video.h"

/* The colours of the pictures: 0 is see-through. From FILLED on each gauge has three: the upper and the lower half of the level that fills
   up, and the level below it. */
enum { BLACK = 1, GOLD, CREAM, BLUE, PALE_BLUE, FILLED, OF_A_GAUGE = 3 };

typedef u8 Dots[STATUS_DOWN][STATUS_ACROSS];

/* A dot of a figure, and a black one wherever nothing is yet round it. */
static void put_edged(Dots dots, int x, int y, u8 colour)
{
    for (int i = 0; i < 9; i++) {
        u8 *at = &dots[y + i / 3 - 1][x + i % 3 - 1];

        if (*at == 0)
            *at = BLACK;
    }
    dots[y][x] = colour;
}

/* ---- figures ---- */

enum { FIGURE_WIDE = 4, FIGURE_HIGH = 6, FIGURE_STEP = FIGURE_WIDE + 1, STROKE = 10 };
enum { ICON_WIDE = 16, LEFT_EDGE = ICON_WIDE + 1, RIGHT_EDGE = ICON_WIDE + 61, UPPER_ROW = 1, LOWER_ROW = 11 };

/* What figures are drawn with: a light colour, and a darker one for their two lowest lines. */
typedef struct Ink { u8 light, dark; } Ink;
static const Ink plain = { CREAM, GOLD }, blue = { PALE_BLUE, BLUE };

static void put_figure(Dots dots, int x, int y, int figure, Ink ink)
{
    enum { LIGHT_LINES = FIGURE_HIGH - 2 };
    static const char figures[STROKE + 1][FIGURE_HIGH][FIGURE_WIDE + 1] = {
        { " ## ", "#  #", "#  #", "#  #", "#  #", " ## " }, { "  # ", " ## ", "  # ", "  # ", "  # ", " ###" },
        { " ## ", "#  #", "   #", "  # ", " #  ", "####" }, { "### ", "   #", " ## ", "   #", "   #", "### " },
        { "#  #", "#  #", "#  #", "####", "   #", "   #" }, { "####", "#   ", "### ", "   #", "   #", "### " },
        { " ## ", "#   ", "### ", "#  #", "#  #", " ## " }, { "####", "   #", "   #", "  # ", " #  ", " #  " },
        { " ## ", "#  #", " ## ", "#  #", "#  #", " ## " }, { " ## ", "#  #", "#  #", " ###", "   #", " ## " },
        { "   #", "   #", "  # ", " #  ", "#   ", "#   " }
    };

    for (int row = 0; row < FIGURE_HIGH; row++)
        for (int column = 0; column < FIGURE_WIDE; column++)
            if (figures[figure][row][column] == '#')
                put_edged(dots, x + column, y + row, row < LIGHT_LINES ? ink.light : ink.dark);
}

static int figures_of(int number) { return number >= 100 ? 3 : number >= 10 ? 2 : 1; }

/* "Now / most" from x on; the place behind it. */
static int put_pair(Dots dots, int x, int y, int now, int most, Ink ink)
{
    const int numbers[2] = { now, most };

    for (int i = 0; i < 2; i++) {
        const int figures = figures_of(numbers[i]);

        for (int left = numbers[i], at = figures - 1; at >= 0; at--, left /= 10)
            put_figure(dots, x + at * FIGURE_STEP, y, left % 10, ink);
        x += figures * FIGURE_STEP;
        if (i == 0) {
            put_figure(dots, x, y, STROKE, ink);
            x += FIGURE_STEP;
        }
    }
    return x;
}

/* ---- what is shown ---- */

/* The number of the player who leads the hero or waits for him, or 0, and the frame round the icon, with round corners too. */
static void put_icon_frame(Dots dots, int player)
{
    enum { HIGH = LOWER_ROW + FIGURE_HIGH + 1, MARK_WIDE = 3, MARK_HIGH = 5 };
    static const char marks[][MARK_HIGH][MARK_WIDE + 1] = {
        { " # ", "## ", " # ", " # ", " # " }, { "## ", "  #", " # ", "#  ", "###" }, { "## ", "  #", " # ", "  #", "## " }
    };

    for (int i = 0; i < MARK_WIDE * MARK_HIGH && player != 0; i++)
        if (marks[player - 1][i / MARK_WIDE][i % MARK_WIDE] == '#')
            put_edged(dots, 1 + i % MARK_WIDE, 1 + i / MARK_WIDE, CREAM);
    for (int i = 0; i < HIGH * ICON_WIDE; i++) {
        const int x = i % ICON_WIDE, y = i / ICON_WIDE;
        const bool side = x == 0 || x == ICON_WIDE - 1, end = y == 0 || y == HIGH - 1;

        if (side != end && dots[y][x] == 0)
            dots[y][x] = GOLD;
    }
}

static KEEP struct { u16 now, most; } hit_points[HEROES];

void plus_status_hit_points(int hero)
{
    hit_points[hero].now = g.actors[hero].hit_points;
    hit_points[hero].most = g.actors[hero].hit_points_most;
}

/* Both have it from Undine on, the first spirit; the boy has no magic. */
static bool has_magic(const Actor *hero)
{
    enum { UNDINE = 1 };

    return hero != &g.actors[BOY] && hero->spells_known[UNDINE] != 0;
}

static int at_most(int value, int most) { return value < most ? value : most; }

static void put_points(Dots dots, int hero)
{
    enum { MOST_HIT_POINTS = 999, MOST_MAGIC = 99 };
    const Actor *a = &g.actors[hero];
    const int now = at_most(a->magic_points, MOST_MAGIC), most = at_most(a->magic_points_most, MOST_MAGIC);

    put_pair(dots, LEFT_EDGE, UPPER_ROW, at_most(hit_points[hero].now, MOST_HIT_POINTS),
        at_most(hit_points[hero].most, MOST_HIT_POINTS), plain);
    if (has_magic(a))
        put_pair(dots, RIGHT_EDGE + 2 - (figures_of(now) + 1 + figures_of(most)) * FIGURE_STEP, UPPER_ROW, now, most, blue);
}

/* The gauge lies in a frame like that of the icons, gold with round corners and a black edge, from `left` to the right edge. */
static void put_gauge(Dots dots, int left, const GaugeShown *gauge, u8 first_colour)
{
    enum { TOP = LOWER_ROW, BOTTOM = TOP + FIGURE_HIGH - 1, LOWER_HALF = TOP + FIGURE_HIGH / 2 };
    const int inside = RIGHT_EDGE - left - 1, filled = gauge->part * inside / gauge->whole;

    for (int x = left + 1; x < RIGHT_EDGE; x++) {
        put_edged(dots, x, TOP, GOLD);
        put_edged(dots, x, BOTTOM, GOLD);
    }
    for (int y = TOP + 1; y < BOTTOM; y++) {
        put_edged(dots, left, y, GOLD);
        put_edged(dots, RIGHT_EDGE, y, GOLD);
        for (int i = 0; i < inside; i++)
            dots[y][left + 1 + i] = i < filled ? (u8)(first_colour + (y >= LOWER_HALF))
                : gauge->below >= 0 ? (u8)(first_colour + 2) : BLACK;
    }
}

static u16 lighter(u16 colour)
{
    enum { HALF_OF_EACH = 0x3DEF, HALF_WHITE = 16 << 10 | 16 << 5 | 16 };

    return (u16)((colour >> 1 & HALF_OF_EACH) + HALF_WHITE);
}

/* The colours of a hero's gauge. One that is as full as it can be shines now and then. */
static void choose_colours(const GaugeShown *gauge, const Actor *hero, u16 colours[OF_A_GAUGE])
{
    enum { SHINES = 8, GOLD_PAIR = 0 };
    const bool ready = gauge->part == gauge->whole && hero->recharge == 0 && hero->charge_level >= hero->weapon_skill;
    const u16 filled = data.recharge_colours[2 * (ready && (g.frame_counter & SHINES) ? GOLD_PAIR : gauge->filled)];

    colours[0] = lighter(filled);
    colours[1] = filled;
    colours[2] = gauge->below >= 0 ? data.recharge_colours[2 * gauge->below] : 0;
}

void plus_status_draw(void)
{
    enum { BLUE_NOW = 31 << 10 | 22 << 5 | 12, PALE_BLUE_NOW = 31 << 10 | 29 << 5 | 23 };
    u16 colours[STATUS_COLOURS] = {
        [GOLD] = data.recharge_colours[0], [CREAM] = data.recharge_colours[1], [BLUE] = BLUE_NOW, [PALE_BLUE] = PALE_BLUE_NOW
    };

    for (int i = 0; i < HEROES; i++) {
        const Actor *hero = &g.actors[i];
        const int first_colour = FILLED + i * OF_A_GAUGE;
        Dots dots = { { 0 } };
        GaugeShown gauge;
        int gauge_at;

        if (!WeaponGaugeShown(hero, &gauge))
            gauge = (GaugeShown){ .whole = 1, .below = -1 };
        put_icon_frame(dots, hero->player != 0 ? hero->player : hero->player_waits);
        put_points(dots, i);
        gauge_at = put_pair(dots, LEFT_EDGE, LOWER_ROW, hero->charge_level, hero->weapon_skill, plain) + 1;
        put_gauge(dots, gauge_at, &gauge, (u8)first_colour);
        choose_colours(&gauge, hero, &colours[first_colour]);
        video_status(i, dots);
    }
    video_status_colours(colours);
}

void plus_status_sprite(int hero)
{
    enum { LINE = 0xC7, COLUMNS = 32, COLUMN = 8 };

    g.sprites[g.sprite_next++] = (Sprite){
        .x = (s16)(g.gauges[hero].column % COLUMNS * COLUMN - ICON_WIDE), .y = (s16)(LINE + view.y),
            .look = (u16)hero, .from = SPRITE_STATUS
    };
}
