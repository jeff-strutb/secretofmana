/* The flight: the shadow of the creature on the ground, cut out with a window. */
#include "engine/flight_parts.h"

#include "data/data.h"

enum { SHAPE_LINES = 16 };

/* The window for each line of the picture; left behind right: none. */
static KEEP s32 left_sides[LINES], right_sides[LINES];

/*
 * @routine C0:95A0 FlightShadowDraw
 * WHAT IT DOES: Shapes the creature's shadow for this frame of the flight.
 * HOW: There is none seen from above, without the creature, from a height of $70 on, or while the last one is still on the
 * screen. The height gives the line on the screen and a row of 16 scales. Each line's half width, from one of four
 * shapes, is multiplied by its scale and set off on both sides of a middle that leans to the side the creature turns to.
 * Seen from the front it has a shape of its own; and while up or down is held without left or right the shape changes to
 * another and back every eight frames. Lines of scale 0 are left out and the later ones move up.
 */
void FlightShadowDraw(void)
{
    enum { TOO_HIGH = 0x70, LINE_LAST = 23, SCALES_LAST = 15, ABOVE_MIDDLE = 16 };
    enum { SHAPE_FRONT = 1, SHAPE_OTHER_WINGS = 2 };
    enum { LEANS_NOT, LEANS_LEFT, LEANS_RIGHT };

    if (g.flight_from_above || g.flight_by_itself || flight.shadow != SHADOW_NONE || g.flight_height >= TOO_HIGH)
        return;

    u16 held = g.pads_held[0];
    int shape = 0;
    if (!(held & (BUTTON_LEFT | BUTTON_RIGHT)) && held & (BUTTON_UP | BUTTON_DOWN) && g.frame_counter & 8)
        shape += SHAPE_OTHER_WINGS;
    if (flight.from_front)
        shape += SHAPE_FRONT;
    int lean = held & BUTTON_LEFT ? LEANS_LEFT : held & BUTTON_RIGHT ? LEANS_RIGHT : LEANS_NOT;

    /* the flight never goes below a height of $10 */
    int step = (g.flight_height >> 2) - 4;
    if (step > LINE_LAST)
        step = LINE_LAST;
    const u8 *half_widths = &data.shadow_half_widths[shape * SHAPE_LINES];
    const u8 *middles = &data.shadow_middles[lean * SHAPE_LINES];
    const u8 *scales = &data.shadow_line_scales[(step < SCALES_LAST ? step : SCALES_LAST) * SHAPE_LINES];

    for (int i = 0; i < LINES; i++) {
        left_sides[i] = 1;
        right_sides[i] = 0;
    }
    int at = data.shadow_lines[step] - ABOVE_MIDDLE;
    for (int i = 0; i < SHAPE_LINES && at < LINES; i++) {
        if (scales[i] == 0)
            continue;
        u8 half = (u8)(half_widths[i] * scales[i] >> 7);
        left_sides[at] = (u8)(middles[i] - half);
        right_sides[at] = (u8)(middles[i] + half);
        at++;
    }
    flight.shadow = SHADOW_READY;
}

/*
 * What the original's FlightSendColours does for the shadow: a new shape is shown for one picture, and the next one has
 * none, as FlightShadowDraw makes none while one is on the screen.
 */
void FlightShadowShow(void)
{
    bool shown = flight.shadow == SHADOW_READY;

    if (shown) {
        video_lines(LINE_WINDOW_1_LEFT, 0, LINES, left_sides);
        video_lines(LINE_WINDOW_1_RIGHT, 0, LINES, right_sides);
    } else {
        video_lines_clear(LINE_WINDOW_1_LEFT);
        video_lines_clear(LINE_WINDOW_1_RIGHT);
    }
    picture.window_use[0] = (WindowUse){ .first = shown };
    picture.window_main = shown ? SHOW_1 : 0;
    flight.shadow = shown ? SHADOW_SHOWN : SHADOW_NONE;
}
