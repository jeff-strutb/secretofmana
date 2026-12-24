/* A round of light that spreads from the hero over the screen and shrinks again, with sparks around it. */
#include "engine/light_ring.h"

#include <stdlib.h>

#include "data/data.h"
#include "engine/effect_pictures.h"
#include "engine/object_tiles.h"
#include "system/state.h"
#include "video/video.h"

enum { ALL_LINES = 256 + VIEW_Y_MOST + 1 };     /* as far as a line of the view can be from the middle, which is a byte */
enum { SPARKS = 20, FIRST_SPRITE = 64, LARGEST = 255, HEIGHTS = 256, TILE_BYTES = 32 };
enum { SPRITES_USE = 4, SUMS_USE = 5 };         /* of picture.window_use */

/* A spark as the game's data has it. */
typedef struct Spark {
    u8 distance;                /* how far it flies */
    u8 time;                    /* how far it is on its way */
    u8 speed;                   /* added to its time each frame */
    u8 direction;               /* 256 to the circle */
    u8 unused;
    u8 picture_time;            /* the low two bits: which of the four pictures */
    u8 tile, look;              /* the two halves of its sprite's look */
} Spark;

static KEEP struct {
    u8 middle_x, middle_y;      /* on the screen */
    u8 size;                    /* half the width of the round */
    bool shrinks;
    u8 circle[HEIGHTS];         /* for each height half the width of a circle of 255 there */
    Spark sparks[SPARKS];
} ring;

/*
 * @routine C2:CB1A EffectLightRingPrepare
 * WHAT IT DOES: Finds the middle of the round: the first hero's place on the screen, at the height of his body.
 */
static void find_middle(void)
{
    const Actor *hero = &g.actors[BOY];

    ring.middle_x = (u8)hero->screen_x;
    ring.middle_y = (u8)(hero->screen_y - (hero->height & 0x7F) - hero->lift);
}

/*
 * @routine C2:CB6F EffectLightRingCircle
 * WHAT IT DOES: Makes the table of a quarter of a circle: for each height half the width there, both up to 255.
 * HOW: For 256 angles the sine is the height and the cosine the width noted there. Heights that no angle hits take the
 * width of the height before; only the first 208 are looked at, above them each is hit.
 */
static void make_circle(void)
{
    enum { ANGLES = 256, FILLED = 208 };

    for (int i = 0; i < HEIGHTS; i++)
        ring.circle[i] = 0;
    for (int angle = 0; angle < ANGLES; angle++) {
        int height = data.quarter_sine[angle];
        int width = data.quarter_sine[ANGLES - angle];
        height = height == 256 ? 255 : height * 255 >> 8;
        width = width == 256 ? 255 : width * 255 >> 8;
        ring.circle[height] = (u8)width;
    }

    u8 before = 255;
    for (int height = 0; height < FILLED; height++) {
        if (ring.circle[height] == 0)
            ring.circle[height] = before;
        before = ring.circle[height];
    }
}

/* Half the width of the round on each line, counted from its middle. Every second line is worked out, the one between
   is the mean of its neighbours. */
static void find_widths(u8 widths[ALL_LINES])
{
    int step = 0xFF00 / (ring.size != 0 ? ring.size : 1);       /* how far a line goes in the circle, in 256ths */
    int height = step;

    for (int line = 0; line < ALL_LINES; line++)
        widths[line] = 0;
    widths[0] = (u8)(ring.size * ring.circle[0] >> 8);
    for (int line = 2; line < ALL_LINES && height < HEIGHTS * 256; line += 2) {
        widths[line] = (u8)(ring.size * ring.circle[height >> 8] >> 8);
        widths[line - 1] = (u8)((widths[line] + widths[line - 2]) >> 1);
        height += step;
    }
}

/* In a view that is higher than the screen: the round's edges on the lines above and below it. */
static void show_beyond_screen(const u8 widths[ALL_LINES], int first, int count)
{
    s32 left[VIEW_Y_MOST], right[VIEW_Y_MOST];

    for (int i = 0; i < count; i++) {
        int half = widths[abs(first + i - ring.middle_y)];

        left[i] = half == 0 ? 1 : ring.middle_x > half ? ring.middle_x - half : 0;
        right[i] = half == 0 ? 0 : ring.middle_x + half < 255 ? ring.middle_x + half : 255;
    }
    video_lines(LINE_WINDOW_1_LEFT, first, count, left);
    video_lines(LINE_WINDOW_1_RIGHT, first, count, right);
}

/* In a view wider than the screen the round goes on past the screen's edges; the edge itself would mean all that lies beyond. */
static void widen(s32 *left, s32 *right, int half)
{
    int from = ring.middle_x - half, to = ring.middle_x + half;

    if (half == 0)
        return;
    *left = from == 0 ? 1 : from < -view.x ? -view.x : from;
    *right = to == 255 ? 254 : to > 255 + view.x ? 255 + view.x : to;
}

/*
 * @routine C2:C9E0 EffectLightRingDraw
 * WHAT IT DOES: Works out the round of light for its size now and shows it.
 * HOW: The window is the round, the light, an eighth of the size in all three colours, is added inside it alone. Half a
 * width of 0 makes an empty window.
 */
static void show_ring(void)
{
    u8 widths[ALL_LINES];
    s32 left[LINES], right[LINES];
    int middle = ring.middle_x;

    find_widths(widths);
    for (int line = 0; line < LINES; line++) {
        int away = abs(line - ring.middle_y);
        int half = away < LINES ? widths[away] : 0;
        left[line] = middle > half ? middle - half : 0;
        /* A mistake of the original: with the middle at the screen's left edge that makes the window all of the line. */
        if (left[line] == middle)
            right[line] = (u8)(middle - 1);
        else
            right[line] = middle + half < 255 ? middle + half : 255;
        if (view.x != 0)
            widen(&left[line], &right[line], half);
    }
    /* the last line of the screen has no edges of its own */
    left[LINES - 1] = left[LINES - 2];
    right[LINES - 1] = right[LINES - 2];
    video_lines(LINE_WINDOW_1_LEFT, 0, LINES, left);
    video_lines(LINE_WINDOW_1_RIGHT, 0, LINES, right);
    if (view.y != 0) {
        show_beyond_screen(widths, -view.y, view.y);
        show_beyond_screen(widths, LINES, view.y);
    }

    u16 light = ring.size >> 3;
    picture.fixed_colour = (u16)(light << 10 | light << 5 | light);
    picture.window_use[SPRITES_USE] = (WindowUse){ 0 };
    picture.window_use[SUMS_USE] = (WindowUse){ .first = true, .first_outside = true };
    picture.clip = NOWHERE;
    picture.prevent = INSIDE;           /* where the window counts, and that is outside the round */
    picture.add_sub_screen = false;
    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    video_sums(SHOW_1 | SHOW_2 | SHOW_SPRITES | SHOW_BACK);
}

/* A sine from the table, at most 255. */
static int sine_at(int angle)
{
    int sine = data.quarter_sine[angle];
    return sine < 256 ? sine : 255;
}

/*
 * @routine C2:CC07 EffectSparkMove
 * WHAT IT DOES: One frame of one spark: it flies out from the middle, slower and slower, and starts again.
 * HOW: When its time is up it starts again, turned by a 32nd of the circle and with another distance; while the round
 * shrinks and is less than half its size it stays out at 255 instead. A spark whose place across or down does not fit in a
 * byte is not drawn: false.
 */
static bool move_spark(Spark *spark, Sprite *sprite)
{
    enum { PICTURE_SPEED = 0x55, FIRST_TILE = 0x20, OTHER_WAY = 0x08, NEAR_OR_FAR = 0x10, HALF_SPRITE = 4 };

    if ((ring.size & 3) == 0) {
        spark->picture_time += PICTURE_SPEED;
        spark->tile = (u8)((spark->picture_time & 3) << 1 | FIRST_TILE);
    }

    int time = spark->time + spark->speed;
    if (time > 255) {
        spark->direction ^= OTHER_WAY;
        spark->distance ^= NEAR_OR_FAR;
        time = 0;
        if (ring.shrinks && ring.size < 128) {
            spark->speed = 0;
            time = 255;
            spark->distance = 255;
        }
    }
    spark->time = (u8)time;

    int distance = (256 - data.quarter_sine[255 - time]) * spark->distance >> 8;
    int angle = spark->direction & 0x3F;
    int quarter = spark->direction >> 6;
    if (quarter & 1)
        angle = 0x3F - angle;
    int across = distance * sine_at(angle * 4) >> 8;
    int down = distance * sine_at(256 - angle * 4) >> 8;
    if (quarter >= 2)
        across = ~across;
    if (quarter == 1 || quarter == 2)
        down = ~down;

    int x = ring.middle_x - HALF_SPRITE + across;
    int y = (u8)(ring.middle_y - HALF_SPRITE) + down;
    if (x < -view.x || x > 255 + view.x || y < -view.y || y > 255 + view.y)
        return false;
    sprite->x = (s16)x;
    sprite->y = (s16)y;
    sprite->look = (u16)(spark->look << 8 | spark->tile);
    sprite->from = SPRITE_COMMON;
    return true;
}

/*
 * @routine C2:CD55 EffectSparksHide
 */
static void hide_sparks(void)
{
    for (int i = 0; i < SPARKS; i++)
        g.sprites[FIRST_SPRITE + i].y = SPRITE_OFF;
}

/*
 * @routine C2:CBEF EffectSparksStep
 * WHAT IT DOES: Moves and draws the twenty sparks of the round of light.
 */
static void step_sparks(void)
{
    Sprite *next = &g.sprites[FIRST_SPRITE];

    for (int i = 0; i < SPARKS; i++)
        if (move_spark(&ring.sparks[i], next))
            next++;
}

/*
 * @routine C2:CD67 EffectSparksPrepare
 * @routine C2:CD70 EffectSparksSendTiles
 * WHAT IT DOES: Loads the sparks' colours, the way an effect on the second hero gets his, and sends their four tiles,
 * with an empty one behind each and eight empty ones in the row below, as the sprites may be large.
 */
static void load_spark_colours(void)
{
    enum { SPARK_COLOURS = 0x83, FIRST_COLOUR = 70, COLOURS = 5 };

    g.actors[GIRL].effect_colours = SPARK_COLOURS;
    EffectPictureGather(&g.actors[GIRL]);
    for (int i = FIRST_COLOUR; i < FIRST_COLOUR + COLOURS; i++)
        g.moved_palettes[128 + i] = g.sprite_palettes[i];
}

static void send_spark_tiles(void)
{
    enum { FIRST_SPARK_TILE = 79, TO = 0x120, ROW_BELOW = 0x130, PICTURES = 4 };
    static const u8 empty[2 * PICTURES * TILE_BYTES];

    for (int i = 0; i < PICTURES; i++) {
        video_tiles(TILES_SPRITES, TO + 2 * i, ObjectTile(&g.actors[GIRL], FIRST_SPARK_TILE + i), 1);
        video_tiles(TILES_SPRITES, TO + 2 * i + 1, empty, 1);
    }
    video_tiles(TILES_SPRITES, ROW_BELOW, empty, 2 * PICTURES);
}

/*
 * @routine C2:CE11 EffectSparksStart
 * WHAT IT DOES: Gives the twenty sparks their first records.
 */
static void start_sparks(void)
{
    for (int i = 0; i < SPARKS; i++)
        ring.sparks[i] = ((const Spark *)data.spark_starts)[i];
}

/* The next size: from 0 up to the largest, which comes twice, and down to 0 again. False when that is over. */
static bool next_size(void)
{
    if (!ring.shrinks) {
        if (ring.size < LARGEST)
            ring.size++;
        else
            ring.shrinks = true;
        return true;
    }
    if (ring.size == 0)
        return false;
    ring.size--;
    return true;
}

/* The picture as the map has it. */
static void put_screen_back(void)
{
    hide_sparks();
    video_lines_clear_all();
    picture.window_use[SPRITES_USE] = (WindowUse){ 0 };
    picture.window_use[SUMS_USE] = (WindowUse){ 0 };
    picture.main = g.map_main_screens;
    picture.prevent = NOWHERE;
    picture.add_sub_screen = true;
    video_sums(g.map_colour_sums);
    picture.fixed_colour = 0;
}

/*
 * @routine C2:C976 EffectLightRing
 * @routine C2:C98B EffectLightRingRun
 * @routine C2:C9D7 EffectLightRingFrame
 * WHAT IT DOES: The whole show of the round of light, which stops the game until it is over.
 * HOW: One frame for each size from 0 to 255 and one for each back to 0. The sparks on the screen are those worked out
 * with the round before.
 */
Progress EffectLightRing(void)
{
    enum { BEGIN, FIRST, GOES_ON };
    static KEEP Step step;

    switch (step_at(&step)) {
    case BEGIN:
        find_middle();
        load_spark_colours();
        g.blank_wanted = WANT_BLANK;
        step_to(&step, FIRST);
        return WAITING;
    case FIRST:
        send_spark_tiles();
        start_sparks();
        make_circle();
        ring.size = 0;
        ring.shrinks = false;
        /* the round takes the place of whatever changed from line to line */
        video_lines_clear_all();
        video_line_colours_clear();
        step_to(&step, GOES_ON);
        break;
    case GOES_ON:
        hide_sparks();
        step_sparks();
        if (!next_size()) {
            put_screen_back();
            return step_end(&step);
        }
        break;
    }
    show_ring();
    g.blank_wanted = WANT_COLOURS | WANT_SPRITES;
    return WAITING;
}
