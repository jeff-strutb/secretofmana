/* The world shown as a globe, which can be turned and travelled round. */
#include "engine/world_maps.h"

#include <string.h>

#include "data/data.h"
#include "engine/flight.h"
#include "engine/flight_ground.h"
#include "engine/flight_map.h"
#include "engine/map_run.h"
#include "engine/pads.h"
#include "input/controls.h"
#include "plus/art.h"
#include "plus/plus.h"
#include "system/frame.h"
#include "system/state.h"
#include "video/video.h"

enum { ROWS = 64, WIDEST = 64, PICTURE = 128, TILE_DOTS = 64 };
enum { NO_FIELD = 255 };                /* the kinds of field are the tiles, one more is the space round the globe */

/*
 * How many frames after a step the globe is seen from the new place, and the next step can follow. The original works the
 * picture out in between as fast as it can. In cycles of the console's clock, 8 for each byte of code or of memory and 6 for
 * each cycle inside the processor:
 *     each of 128 rows: 1477 to find it, 1219 to begin its unpacking                       345,088
 *     each of 6406 pairs of dots, one to the left and one to the right: 308 + 340        4,151,088
 *     unpacking the 128 rows, 158 a field, or 414 for a run and 74 for each field in it  6,426,845 (the mean; 6,210,296 to 6,630,446)
 *     all of it                                                                         10,923,021
 *     a frame: 262 lines of 1364, less 40 a line for the memory's refresh, less some 4000 for the vertical blank   342,888
 * That is 31.9 frames, so it is ready for the 32nd, and goes to the screen in three parts, one a frame.
 */
/* a "New Game +" has the world unpacked, and less to work out for a dot */
enum { GLOBE_STEP_FRAMES = 34, GLOBE_STEP_FRAMES_PLUS = 13 };

static KEEP struct {
    u16 x, y;                   /* the field in the middle, of the world's 512 each way */
    u8 fade;                    /* 1 to 63 while the picture becomes light, then 0 */
    int wait;                   /* frames until the picture of the last step is ready, 0 for none */
    u8 half_width[ROWS];        /* of each row from the edge to the middle, in dots */
    u8 away[ROWS][WIDEST];      /* how far round the world each dot lies, from the row's middle outwards, in fields */
} globe;

/*
 * @routine C0:AAD2 MapGlobeMakeRows
 * WHAT IT DOES: Works out the shape of the globe: how wide each row is, and how far round the world each of its dots lies.
 * HOW: The cosine of a row's angle north or south gives its width. A dot's share of that, in 64ths, is looked up in the
 * curve; the dot at the edge has the last entry, whatever the width.
 */
static void make_rows(void)
{
    for (int row = 0; row < ROWS; row++) {
        int angle = data.globe_row_angles[ROWS - 1 - row];
        int width = data.quarter_sine[255 - angle] >> 2;

        globe.half_width[row] = (u8)width;
        for (int dot = 0; dot < width - 1; dot++)
            globe.away[row][dot] = data.globe_curve[dot * 64 / width];
        globe.away[row][width - 1] = data.globe_curve[63];
    }
}

/*
 * @routine C0:AA14 MapGlobeDraw
 * @routine C0:A6F5 MapGlobeSendPart
 * @routine C0:A615 MapGlobeClear
 * WHAT IT DOES: Makes the picture of the globe as seen from above the place in the middle and shows it.
 * HOW: The curve gives for each row how far north or south of the middle it lies in the world.
 */
static void draw(void)
{
    static KEEP u8 tiles[PICTURE][PICTURE];

    memset(tiles, NO_FIELD, sizeof tiles);
    for (int line = 0; line < PICTURE; line++) {
        bool south = line >= ROWS;
        int row = south ? PICTURE - 1 - line : line;
        int from_middle = data.globe_curve[ROWS - 1 - row];
        u8 room[WORLD_FIELDS];
        const u8 *fields = WorldRow(south ? globe.y + from_middle : globe.y - from_middle, room);

        for (int dot = 0; dot < globe.half_width[row]; dot++) {
            int away = globe.away[row][dot];
            tiles[line][PICTURE / 2 - 1 - dot] = fields[(globe.x - away) & (WORLD_FIELDS - 1)];
            tiles[line][PICTURE / 2 + dot] = fields[(globe.x + away) & (WORLD_FIELDS - 1)];
        }
    }
    video_map_tiles(MAP_GROUND, 0, 0, PICTURE, PICTURE, tiles[0]);
}

/* A number of the matrix three and a half times. */
static s16 enlarge(s16 number)
{
    return (s16)(number * 4 - (number >> 1));
}

/*
 * @routine C0:A9E1 MapGlobeTurn
 * @routine C0:A691 MapGlobeSetMatrix
 * WHAT IT DOES: Turns the picture of the globe to the heading.
 */
static void turn(void)
{
    enum { SCALE = 0xFF };

    FlightHeadingSines(g.flight_heading);
    FlightScaleMatrix(SCALE);
    g.flight_matrix_cosine = enlarge(g.flight_matrix_cosine);
    g.flight_matrix_sine = enlarge(g.flight_matrix_sine);
    picture.ground.a = g.flight_matrix_cosine;
    picture.ground.b = g.flight_matrix_sine;
    picture.ground.c = (s16)-g.flight_matrix_sine;
    picture.ground.d = g.flight_matrix_cosine;
}

/*
 * @routine C0:A841 MapGlobeSetUp
 * WHAT IT DOES: Sets the screen up for the globe: one turning layer whose tiles are plain squares, one colour for each kind
 * of field, and nothing beyond its picture.
 */
static void set_up_screen(void)
{
    static const u16 black = 0;
    u8 dots[TILE_DOTS];

    video_screen(SCREEN_GLOBE);
    video_plain();
    video_sums(0);
    picture.direct_colours = true;
    picture.main = SHOW_1 | SHOW_SPRITES;
    picture.sub = 0;
    picture.ground.outside = 1;
    picture.ground.flip_x = false;
    picture.ground.flip_y = false;
    picture.ground.centre_x = 0x200;
    picture.ground.centre_y = 0x200;
    picture.ground.x = 0x180;
    picture.ground.y = 0x190;
    video_colours(0, 1, &black);

    for (int kind = 0; kind <= NO_FIELD; kind++) {
        memset(dots, kind == NO_FIELD ? 0 : data.field_colours[plus_kind_of_field((u8)kind)], sizeof dots);
        video_ground_tiles(TILES_GROUND, kind, dots, 1);
    }
}

/* The globe over the place of the flight, still dark. */
void GlobeSetUp(void)
{
    ScreenSwitchOff();
    FlightClear();
    set_up_screen();
    MapWorldMarksSetUp();
    make_rows();
    globe.x = g.world_x >> 3;
    globe.y = g.world_y >> 3;
    globe.fade = 1;
    globe.wait = 0;
    turn();
    draw();
}

/*
 * @routine C0:A7D8 MapGlobeSteer
 * WHAT IT DOES: Reads the pad for the globe: R, in a "New Game +" Start too, asks for the flat map, B leaves, left and right turn, up and
 * down travel along the heading.
 * HOW: The two buttons count in every frame; the original reads the pad only when the picture of the last step is ready.
 */
static WorldMapEnd look_at_buttons(void)
{
    FlightReadPads();
    if (flow_leaving())
        return WORLD_MAP_GOES_ON;
    const u16 other = plus(PLUS_ENHANCED_WORLD_MAP) ? BUTTON_R | BUTTON_START : BUTTON_R;
    if (g.pads_pressed[0] & other) {
        g.pads_pressed[0] &= (u16)~other;
        return WORLD_MAP_OTHER;
    }
    if (g.pads_pressed[0] & BUTTON_B) {
        g.pads_pressed[0] &= (u16)~BUTTON_B;
        return WORLD_MAP_LEFT;
    }
    return WORLD_MAP_GOES_ON;
}

static void steer(void)
{
    enum { SLOWNESS = 11 };

    if (g.pads_held[0] & (BUTTON_LEFT | BUTTON_RIGHT)) {
        FlightTurnByPad();
        turn();
    }
    if (g.pads_held[0] & (BUTTON_UP | BUTTON_DOWN)) {
        FlightStep step = FlightSplitSpeed(SLOWNESS);
        int way = g.pads_held[0] & BUTTON_DOWN ? 1 : -1;
        globe.x = (u16)(globe.x + way * step.x);
        globe.y = (u16)(globe.y + way * step.y);
        globe.wait = plus(PLUS_ENHANCED_WORLD_MAP) ? GLOBE_STEP_FRAMES_PLUS : GLOBE_STEP_FRAMES;
    }
}

/*
 * @routine C0:A733 MapGlobeRun
 * @routine C0:A64A MapGlobeVerticalBlank
 * @routine C0:A6D4 MapGlobeFade
 * WHAT IT DOES: One frame of the globe: moves it by the pad, unless it is still becoming light or the picture of the last
 * step is not ready. The branch of the original's fade that darkens is never asked for.
 */
WorldMapEnd GlobeFrame(void)
{
    enum { FADE_FRAMES = 63, FRAMES_A_STEP = 4 };

    WorldMapEnd end = look_at_buttons();

    if (end != WORLD_MAP_GOES_ON || flow_leaving())
        return end;
    if (globe.fade == 0 && globe.wait == 0)
        steer();

    /* this frame is counted when it ends (system/frame.h) */
    MapWorldFrameMiddle((u16)(g.frame_counter + 1));
    if (globe.fade != 0) {
        picture.dark = false;
        picture.brightness = globe.fade / FRAMES_A_STEP;
        globe.fade = globe.fade < FADE_FRAMES ? globe.fade + 1 : 0;
    } else if (globe.wait != 0 && --globe.wait == 0) {
        draw();
    }
    return WORLD_MAP_GOES_ON;
}

static KEEP Step shown;                 /* a WorldMap; a Step, so that a new part of the game finds none */

WorldMap WorldMapShown(void) { return (WorldMap)step_at(&shown); }

/* What no other screen wants, and does not set itself. */
static Progress leave(Step *step, FrameEnd end_before)
{
    picture.direct_colours = false;
    picture.ground.outside = 0;
    frame_end_set(end_before);
    step_to(&shown, NO_WORLD_MAP);
    return step_end(step);
}

/*
 * @routine C0:A5CC MapGlobeShow
 * @routine C0:A638 MapGlobeSetBlank
 */
Progress MapGlobeShow(WorldMap first)
{
    enum { BEGIN, TO_GLOBE, GLOBE, TO_FLAT, FLAT };
    static KEEP Step step;
    static KEEP FrameEnd end_before;

    for (;;) {
        WorldMapEnd end;

        switch (step_at(&step)) {
        case BEGIN:
            end_before = frame_end_set(FRAME_END_GLOBE);
            step_to(&step, first == WORLD_MAP_FLAT ? TO_FLAT : TO_GLOBE);
            break;
        case TO_GLOBE:
            frame_end_set(FRAME_END_GLOBE);
            step_to(&shown, WORLD_MAP_GLOBE);
            GlobeSetUp();
            step_to(&step, GLOBE);
            break;
        case TO_FLAT:
            frame_end_set(FRAME_END_FLAT_MAP);
            step_to(&shown, WORLD_MAP_FLAT);
            FlatMapSetUp();
            step_to(&step, FLAT);
            break;
        case GLOBE:
            end = GlobeFrame();
            if (end == WORLD_MAP_GOES_ON)
                return WAITING;
            if (end == WORLD_MAP_LEFT)
                return leave(&step, end_before);
            step_to(&step, TO_FLAT);
            break;
        case FLAT:
            end = FlatMapFrame();
            if (end == WORLD_MAP_GOES_ON)
                return WAITING;
            if (end == WORLD_MAP_LEFT)
                return leave(&step, end_before);
            step_to(&step, TO_GLOBE);
            break;
        }
    }
}
