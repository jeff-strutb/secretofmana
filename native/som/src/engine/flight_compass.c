/* The compass at the top of the screen during a flight. */
#include "engine/flight_parts.h"

#include "data/data.h"

enum { COMPASS_TILE = 0x100, COMPASS_TILES = 5 };
enum { MARKS = 8, MARK_STEPS = 128 };           /* round a circle of 1024 */
enum { FIRST_SPRITE = 64, END_SPRITE = 104 };   /* the original has 20; a wider view shows more marks */

/*
 * @routine C1:FDB8 FlightCompassLoad
 * WHAT IT DOES: Loads the five tiles of the compass.
 */
void FlightCompassLoad(void)
{
    video_tiles(TILES_SPRITES, COMPASS_TILE, data.flight_compass_tiles, COMPASS_TILES);
}

/*
 * @routine C1:FE58 FlightCompassDrawMark
 * WHAT IT DOES: Draws one mark of the compass, three or four sprites beside each other; gives the next free sprite.
 * HOW: The middle of the mark is one and a half dots a step away from the middle of the screen. Marks between two
 * main directions have four sprites, the others three. One that is quite outside the screen is left out.
 */
static int draw_mark(int away, const u16le *looks, int count, int sprite)
{
    enum { MIDDLE = 128, LINE = 16, WIDE = 8, RIGHT_EDGE = 256 };

    int x = MIDDLE - (away + (away >> 1)) - count * WIDE / 2;
    for (int i = 0; i < count; i++, x += WIDE) {
        if (x < -WIDE - view.x || x >= RIGHT_EDGE + view.x)
            continue;
        g.sprites[sprite].x = (s16)x;
        g.sprites[sprite].y = LINE;
        g.sprites[sprite].look = looks[i];
        sprite++;
    }
    return sprite;
}

/*
 * @routine C1:FDE4 FlightCompassDraw
 * WHAT IT DOES: Draws the parts of the compass that are in sight, the hovering thing behind them, and hides the rest of
 * the sprites from the 64th on that are theirs.
 * HOW: The way from the heading to a mark is taken the shorter way round, and marks less than 128 steps to either
 * side are drawn: two at most, but more in a view that is wider than the screen. Neither is there in the view from above or in
 * a flight that goes by itself.
 */
void FlightCompassDraw(void)
{
    enum { CIRCLE = 1024 };
    int steps = MARK_STEPS + view.x;

    int sprite = FIRST_SPRITE;
    if (!g.flight_from_above && !g.flight_by_itself) {
        const u16le *mark = data.compass_mark_lists;
        for (int i = 0; i < MARKS; i++) {
            int looks = i & 1 ? 4 : 3;
            int away = mark[0] - g.flight_heading;
            if (away >= CIRCLE / 2)
                away -= CIRCLE;
            else if (away < -CIRCLE / 2)
                away += CIRCLE;
            if (away >= -steps && away < steps)
                sprite = draw_mark(away, mark + 1, looks, sprite);
            mark += 1 + looks;
        }
        sprite = FlightHoverUpdate(sprite);
        if (flow_leaving())
            return;
    }
    for (; sprite < END_SPRITE; sprite++) {
        g.sprites[sprite].x = 0xFF;
        g.sprites[sprite].y = SPRITE_OFF;
    }
}
