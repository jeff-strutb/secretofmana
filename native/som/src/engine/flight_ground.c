/* The flight: the ground, turned, scaled and laid flat for every line of the screen, and the haze over it. */
#include "engine/flight_ground.h"

#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "engine/flight_shows.h"
#include "system/state.h"
#include "video/video.h"

enum { LINES_NEAR = 127, LINES_MOST = LINES_NEAR + 32 + VIEW_Y_MOST };

/* The ground line by line, from the horizon down. */
typedef struct GroundLines {
    s32 cosine[LINES_MOST];             /* the first and the last number of the matrix */
    s32 sine[LINES_MOST];               /* the second */
    s32 sine_other[LINES_MOST];         /* the third: the sine with the other sign */
    s32 row[LINES_MOST];                /* the scroll down */
} GroundLines;

/* The original fills two sets in turn, and the lines of each last until it is filled again. That shows in two places: see
   FlightGroundShowLines and lay_lines. The set shown last outlives a flight. */
static KEEP GroundLines sets[2];
static KEEP bool second_shown;

void FlightGroundForget(void)
{
    g.flight_show = (FlightShow){ 0 };
    g.flight_by_itself = false;
    g.flight_sine = 0;
    g.flight_cosine = 0;
    g.flight_row_wanted = NO_EDGE;
    g.flight_column_wanted = NO_EDGE;
    second_shown = false;
}

/* The quarter of the circle a heading lies in: the cosine is negative in 1 and 2, the sine in 2 and 3. */
static int quarter_of(u16 heading) { return heading >> 8 & 3; }

/* Five eighths of a sine, for the ground laid flat. */
static int flat_share(int sine)
{
    sine = abs(sine);
    return ((sine >> 2) + sine + (sine >> 1 & 1)) >> 1;
}

/*
 * Fills a set. The row goes on by the same step from line to line, the scale of a line is the height by a number that
 * grows by one each line. A bit of the sine's product now and then adds a 256th of a row to the next line; only the
 * lines after the first 128 do not have that. When the flight is high, one line fewer is made than the screen
 * shows: the last one is then as this set had it when the flight was higher. A view that is higher than the original's screen needs
 * more lines, and there none is missing.
 */
static void lay_lines(GroundLines *set)
{
    enum { ROWS_AHEAD = 0x128, WITHOUT_MORE = 0x18 };
    int height = g.flight_height >> 2;
    int divisor = height + 1;
    int quarter = quarter_of(g.flight_heading);
    int flat_cosine = flat_share(g.flight_cosine);
    int flat_sine = flat_share(g.flight_sine);
    bool cosine_negative = quarter == 1 || quarter == 2;
    bool sine_negative = quarter >= 2;

    int more = divisor > WITHOUT_MORE ? (divisor - WITHOUT_MORE + 1) / 2 : 1;
    int step = 0x0F00 / height;
    int row = ((g.world_y & 0x3FF) - ROWS_AHEAD) * 256;
    int extra = divisor >= WITHOUT_MORE;

    int lines = view.y == 0 ? LINES_NEAR + more : LINES_MOST;
    for (int line = 0; line < lines; line++) {
        row += step + extra;
        set->row[line] = row >> 8;

        int scale = height * 256 / (divisor + line);
        int number = scale * flat_cosine >> 6;
        set->cosine[line] = cosine_negative ? ~number : number;

        int product = scale * flat_sine;
        number = product >> 6;
        set->sine[line] = sine_negative ? ~number : number;
        set->sine_other[line] = sine_negative ? number : ~number;
        extra = line < LINES_NEAR ? product >> 5 & 1 : 0;
    }
}

/* A number and a half of it more, rounded up. */
static s16 half_as_much_again(s16 number)
{
    return (s16)(number + (number >> 1) + (number & 1));
}

/*
 * @routine C0:929C FlightMakeGroundFromAbove
 * WHAT IT DOES: Works out the matrix for a ground seen from straight above.
 * HOW: When the heroes fly without the creature the show's own scale counts, and the result made half as large
 * again. Otherwise it is the height plus 4, and while the view spins it follows the count: all of it on the
 * way up, three eighths of it and a bit on the way down.
 */
static void make_ground_from_above(void)
{
    if (g.flight_by_itself && !(g.flight_kind & FLIGHT_CIRCLES)) {
        FlightScaleMatrix(g.flight_show.scale);
        g.flight_matrix_cosine = half_as_much_again(g.flight_matrix_cosine);
        g.flight_matrix_sine = half_as_much_again(g.flight_matrix_sine);
        return;
    }
    if (g.flight_spin_count == 0) {
        FlightScaleMatrix(g.flight_height + 4);
        return;
    }
    int scale = 0x3F - g.flight_spin_count;
    if (g.flight_spin != SPIN_UP) {
        scale >>= 2;
        scale = (scale >> 1) + scale + 1;
    }
    FlightScaleMatrix(scale);
}

/*
 * @routine C0:908B FlightMakeGround
 * @routine C0:90FA FlightFillGroundFirst
 * @routine C0:91C7 FlightMakeGroundSecond
 * @routine C0:91CF FlightFillGroundSecond
 * WHAT IT DOES: Works out how the ground lies on the screen for this frame of the flight: seen from the
 * creature's height and in its direction, line by line.
 * HOW: Seen from straight above one matrix does for the whole screen. Otherwise the height decides how fast the
 * rows of the map go by and how the scale falls from the horizon down. The set that is not on the screen is filled.
 */
void FlightMakeGround(void)
{
    FlightHeadingSines(g.flight_heading);
    if (g.flight_from_above) {
        make_ground_from_above();
        second_shown = false;
        return;
    }
    second_shown = !second_shown;
    lay_lines(&sets[second_shown]);
}

void FlightGroundLayAgain(void) { lay_lines(&sets[second_shown]); }

void FlightGroundShowLines(int horizon)
{
    const GroundLines *set = &sets[second_shown];
    int lines = LINES - horizon + view.y;
    s32 sine_other[LINES_MOST];

    /* A mistake of the original: of the places of the second set's lines it writes one twice and never that of
       the third number's lines from the 128th on, so that these always come from the first set. In a higher view that would
       be most of the ground. */
    memcpy(sine_other, set->sine_other, sizeof sine_other);
    if (view.y == 0)
        memcpy(&sine_other[LINES_NEAR], &sets[0].sine_other[LINES_NEAR], sizeof sine_other - LINES_NEAR * sizeof *sine_other);

    video_lines(LINE_GROUND_A, horizon, lines, set->cosine);
    video_lines(LINE_GROUND_B, horizon, lines, set->sine);
    video_lines(LINE_GROUND_C, horizon, lines, sine_other);
    video_lines(LINE_GROUND_D, horizon, lines, set->cosine);
    video_lines(LINE_GROUND_Y, horizon, lines, set->row);
    /* Another mistake that shows: hills and ground share the register of the scroll down, and on the first line, which still
       has the hills, it holds the ground's row already. The hills' map came round after 256 lines. */
    video_lines_same(LINE_SCROLL_Y_1, horizon, 1, ((set->row[0] + horizon) & 0xFF) - horizon);
}

/*
 * @routine C0:92E8 FlightScaleMatrix
 * WHAT IT DOES: Makes the two numbers of a matrix that turns and scales the whole ground.
 */
void FlightScaleMatrix(int scale)
{
    int cosine = scale * abs(g.flight_cosine) >> 8;
    int sine = scale * abs(g.flight_sine) >> 8;

    g.flight_matrix_cosine = (s16)((g.flight_cosine < 0 ? -cosine : cosine) * 2);
    g.flight_matrix_sine = (s16)((g.flight_sine < 0 ? -sine : sine) * 2);
}

/*
 * @routine C0:9332 FlightHeadingSigns
 * @routine C0:9368 FlightHeadingSines
 * WHAT IT DOES: Looks up sine and cosine of the heading.
 * HOW: The table holds a quarter of the circle in 256 steps, 256 standing for 1; the cosine is read from its other
 * end, and in every second quarter the two change places.
 */
void FlightHeadingSines(u16 heading)
{
    int at = heading & 0xFF;
    int quarter = quarter_of(heading);
    int rising = data.quarter_sine[at];
    int falling = data.quarter_sine[256 - at];

    int sine = quarter & 1 ? falling : rising;
    int cosine = quarter & 1 ? rising : falling;
    g.flight_sine = (s16)(quarter >= 2 ? -sine : sine);
    g.flight_cosine = (s16)(quarter == 1 || quarter == 2 ? -cosine : cosine);
}

/*
 * @routine C2:AFA9 FlightHazeStrength
 * WHAT IT DOES: Works out how strong the haze over the ground is at a distance from its far end.
 * HOW: The square of the distance divided by 144: 64 gives 28, near the most a colour can have.
 */
u8 FlightHazeStrength(int distance)
{
    return (u8)(distance * distance / 144);
}
