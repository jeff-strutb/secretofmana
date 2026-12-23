/* The flight: the end of a pass, when its picture goes to the screen. */
#include "engine/flight_parts.h"

#include "engine/flight_ground.h"
#include "engine/flight_horizon.h"
#include "engine/flight_load.h"
#include "engine/flight_shows.h"

enum { MODE_SKY = 1, MODE_GROUND = 7 };                 /* picture.mode */
enum { MIDDLE_X = 128, MIDDLE_Y = 112, GROUND_DOTS = 1024 };

/*
 * @routine C0:882B FlightSendPictures
 * WHAT IT DOES: Shows the sprites and the next two of the ground's 64 moving tiles and, in the shows in circles, the
 * next tile of the ground that comes out of the mist.
 */
static void show_pictures(void)
{
    enum { PAIR_DOTS = 128, PAIRS_ON_SCREEN = 8, TILE_DOTS = 64 };

    video_sprites(g.sprites);
    video_ground_tiles(TILES_GROUND, GROUND_TILES_MOVING + flight.moving_picture % PAIRS_ON_SCREEN * 2,
                       &g.flight_moving_pictures[flight.moving_picture * PAIR_DOTS], 2);
    if (g.flight_kind & FLIGHT_CIRCLES)
        video_ground_tiles(TILES_GROUND, GROUND_TILES_SHOWN + flight.mist_picture,
                           &g.flight_ground_shown[flight.mist_picture * TILE_DOTS], 1);
}

/*
 * @routine C0:8A79 FlightSendColours
 * WHAT IT DOES: Makes the flight flash while the hovering thing is in the sky: in the first quarter of every 512 frames all
 * colours are now those without red, now the real ones. The shadow's window is FlightShadowShow's.
 */
static void show_flash(void)
{
    enum { QUIET = 0x180, REAL = 0x22, HALF = 128 };

    if (!(g.flight_kind & FLIGHT_HOVERING) || g.frame_counter & QUIET)
        return;
    if (g.frame_counter & REAL) {
        video_colours(0, HALF, g.screen_palettes);
        video_colours(HALF, HALF, g.sprite_palettes);
    } else {
        video_colours(0, 2 * HALF, g.map_colours);
    }
}

/* The whole screen is ground, seen from above: one matrix and one scroll. */
static void show_from_above(void)
{
    static const LineEffect slanted_only[] = {
        LINE_MODE, LINE_FIXED_COLOUR, LINE_SCROLL_Y_1, LINE_GROUND_A, LINE_GROUND_B, LINE_GROUND_C, LINE_GROUND_D, LINE_GROUND_Y
    };
    for (int i = 0; i < COUNT(slanted_only); i++)
        video_lines_clear(slanted_only[i]);

    picture.mode = MODE_GROUND;
    picture.fixed_colour = 0;
    picture.ground.a = g.flight_matrix_cosine;
    picture.ground.b = g.flight_matrix_sine;
    picture.ground.c = -g.flight_matrix_sine;
    picture.ground.d = g.flight_matrix_cosine;
    picture.ground.x = flight.ground_x;
    picture.ground.y = (s16)(g.world_y % GROUND_DOTS - MIDDLE_Y);
}

/* The haze over the ground, brightest at the horizon: for 64 lines, of which the flight has the more behind it the lower it
   flies. It is the same for red, green and blue. */
static void show_haze(int horizon)
{
    enum { HAZE_LINES = 64, ALL_COLOURS = 1 + (1 << 5) + (1 << 10) };
    s32 haze[LINES] = { 0 };

    for (int i = horizon; i < LINES; i++) {
        int line = flight.haze_from + i - horizon;
        if (line < HAZE_LINES)
            haze[i] = FlightHazeStrength(HAZE_LINES - line) * ALL_COLOURS;
    }
    video_lines(LINE_FIXED_COLOUR, 0, LINES, haze);
}

/*
 * Hills and sky above, ground below. The height decides at which line the ground begins: its numbers, its scroll down
 * and the haze from that line on, the turned layer itself one line later. While the flight stands still by itself, turned
 * round and round or on its way into the hovering thing, the ground has the scroll across of the step before the last one,
 * a slip of the original that shows as a small jump.
 */
static void show_slanted(void)
{
    enum { LINE_LOWEST = 0x4C, STEPS = 31 };

    int height = g.flight_height >> 3;
    flight.horizon = (u8)(LINE_LOWEST + STEPS - height);

    picture.mode = MODE_SKY;
    picture.text_in_front = false;
    video_lines_clear(LINE_MODE);
    video_lines_same(LINE_MODE, flight.horizon + 1, LINES - flight.horizon - 1, MODE_GROUND);

    FlightHorizonShow();
    picture.scroll[0].y = (s16)(STEPS - height);
    picture.scroll[1].y = (s16)((height >> 1) + height - 1);

    bool held_still = flight.entering != 0 || g.flight_spin != SPIN_NONE;
    picture.ground.x = held_still ? flight.ground_x_before : flight.ground_x;
    video_lines_clear(LINE_SCROLL_Y_1);
    FlightGroundShowLines(flight.horizon);
    show_haze(flight.horizon);
}

/*
 * @routine C0:88CF FlightVerticalBlank
 * @routine C0:890B FlightShowGround
 * WHAT IT DOES: Shows the pass that is over: its brightness, its sprites and pictures, how the ground lies, and the
 * hills above it. The frame counter goes on.
 * HOW: While one view changes to the other that change has its own brightness; while the view spins it goes by the count.
 */
void FlightShowFrame(void)
{
    enum { BRIGHTEST = 15 };

    g.frame_counter++;

    picture.dark = false;
    if (g.flight_fade != VIEW_STAYS)
        picture.brightness = g.flight_fade_brightness;
    else if (g.flight_spin != SPIN_NONE)
        picture.brightness = (u8)(BRIGHTEST - (g.flight_spin_count >> 2));
    else
        picture.brightness = g.screen_brightness;

    show_pictures();
    show_flash();
    FlightShadowShow();

    picture.main = SHOW_1 | SHOW_2 | SHOW_SPRITES;
    picture.ground.centre_x = (s16)(g.world_x % GROUND_DOTS);
    picture.ground.centre_y = (s16)(g.world_y % GROUND_DOTS);
    if (g.flight_from_above)
        show_from_above();
    else
        show_slanted();
}

/* From above one matrix does for a view of any shape. */
void FlightFollowView(void)
{
    if (!video_shows_flight() || picture.dark || g.flight_from_above)
        return;
    FlightGroundLayAgain();
    show_slanted();
}

/*
 * @routine C0:83C8 FlightScrollGround
 * WHAT IT DOES: Works out the scroll across of the ground from the place in the world, which stands in the middle of the
 * screen. That of the step before is kept.
 */
void FlightScrollGround(void)
{
    flight.ground_x_before = flight.ground_x;
    flight.ground_x = (s16)(g.world_x % GROUND_DOTS - MIDDLE_X);
}
