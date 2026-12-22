/* The flight: the big thing that hovers in the sky. Its place in the world, its picture, how it looks from where the
 * flight is, and flying into it. */
#include "engine/flight_parts.h"

#include <stdlib.h>

#include "data/data.h"
#include "engine/flight_shows.h"

enum { WORLD = 4096 };                  /* the world comes round after so many dots */
enum { HOVER_HEIGHT = 0xD0 };           /* how high it hovers */
enum { SQUARE_INSIDE = 10 };            /* the square of the world it leads to */

static u16 in_world(int place) { return (u16)(place & (WORLD - 1)); }

/*
 * @routine C2:B091 FlightHoverPushAway
 * WHAT IT DOES: Sees to it that the hovering thing is not too near when the flight begins again.
 * HOW: Only the distance across counts. If it is less than 128 dots the thing is set 128 dots away. When the two stand on
 * either side of the place where the world comes round, that is on the other side of the flight than it was.
 */
void FlightHoverPushAway(void)
{
    enum { NEAREST = 128 };

    int away = in_world(g.world_x) - g.flight_hover_x;
    bool beyond = away < 0;
    if (away <= -WORLD / 2)
        away += WORLD;                  /* 1 to 2048 */
    else if (away < 0)
        away = -away - 1;               /* 128 itself still counts as too near */
    else if (away >= WORLD / 2)
        away = WORLD - 1 - away;
    if (away >= NEAREST)
        return;
    g.flight_hover_x = in_world(g.world_x + (beyond ? NEAREST : -NEAREST));
}

/*
 * @routine C2:B0D7 FlightHoverPlace
 * WHAT IT DOES: Gives the hovering thing a new place in the world, some way from the flight.
 * HOW: A number that goes on by $37 each time makes the distance: 0 to 127 dots forward or 1 to 128 back across, 256 to
 * 383 dots back down. What runs over in one of the sums adds a dot to the next, so the place moves by one now and then.
 */
void FlightHoverPlace(bool one_more)
{
    enum { MIX_STEP = 0x37, RUNS_OVER = 0x10000 };
    static KEEP u16 mix;

    int sum = mix + MIX_STEP + one_more;
    mix = (u16)sum;

    int part = mix & 0xFF;
    bool back = part >= 0x80;
    sum = (back ? RUNS_OVER + 0x7F - part : part) + g.world_x + back;
    g.flight_hover_x = in_world(sum);

    one_more = sum >= RUNS_OVER;
    g.flight_hover_y = in_world(g.world_y - 0x101 - (mix & 0x7F) + one_more);
}

/* The hovering thing is not steady: every 512 frames it begins to drift, for up to 63 frames. */
static void drift(void)
{
    enum { EVERY = 512, WAY_STEP = 0x4B, TIME_BITS = 0x3F, TO_RIGHT = 0x40, UPWARDS = 0x80, STEP = 6 };

    if (g.frame_counter % EVERY == 0 && flight.lift == 0) {
        flight.drift_way += WAY_STEP;
        flight.drift_time = flight.drift_way & TIME_BITS;
    }
    if (flight.drift_time == 0)
        return;
    flight.drift_time--;
    g.flight_hover_x = in_world(g.flight_hover_x + (flight.drift_way & TO_RIGHT ? STEP : -STEP));
    g.flight_hover_y = in_world(g.flight_hover_y + (flight.drift_way & UPWARDS ? -STEP : STEP));
}

/* How the hovering thing appears to the flight. */
typedef struct HoverSight {
    int away_x, away_y;                 /* in the world, the shorter way round */
    u8 x, y;                            /* on the screen */
    int size;                           /* its picture, 0 far to 7 near */
} HoverSight;

/* A distance in the world, taken the shorter way round. */
static int shorter_way(int distance)
{
    if (distance <= -WORLD / 2)
        return distance + WORLD;
    return distance >= WORLD / 2 ? distance - WORLD : distance;
}

/* A distance times a sine whose 1 is 256; the size is rounded down. */
static int times(int distance, int sine)
{
    int size = abs(distance * sine) >> 8;
    return (distance < 0) != (sine < 0) ? -size : size;
}

/*
 * @routine C2:B287 FlightHoverProject
 * WHAT IT DOES: Finds where on the screen the hovering thing appears to the flight, and how far it is. False: out of sight.
 * HOW: The distance is turned by the heading. Only what is 8 to 511 dots ahead and less than 336 to the side can
 * be seen. Then side by depth, and the difference of the heights by depth, give the place on the screen, counted from
 * the horizon of the picture before.
 */
static bool project(HoverSight *seen)
{
    enum { DEEPEST = 512, NEAREST = 8, WIDEST = 336, FARTHEST_ON_SCREEN = 128, MIDDLE_X = 128, UP = 32 };

    int dx = shorter_way(g.flight_hover_x - in_world(g.world_x));
    int dy = shorter_way(g.flight_hover_y - in_world(g.world_y));
    seen->away_x = dx;
    seen->away_y = dy;

    int angle = g.flight_heading & 0xFF;
    int quarter = g.flight_heading >> 8 & 3;
    int sine = data.quarter_sine[quarter & 1 ? 256 - angle : angle];
    int cosine = data.quarter_sine[quarter & 1 ? angle : 256 - angle];
    if (quarter >= 2)
        sine = -sine;
    if (quarter == 1 || quarter == 2)
        cosine = -cosine;
    int side = times(dx, cosine) - times(dy, sine);
    int behind = times(dy, cosine) + times(dx, sine);

    int depth = -behind;
    if (depth < NEAREST || depth >= DEEPEST || abs(side) >= WIDEST)
        return false;
    int half_depth = depth >> 1;

    int width = abs(side) >> 1;
    width -= width >> 2;
    int less = 256 - half_depth;
    int across = width / (half_depth + (less >> 3) + (less >> 2 & 1));
    if (across >= FARTHEST_ON_SCREEN)
        return false;
    seen->x = (u8)(MIDDLE_X + (side < 0 ? -1 - across : across));

    int above = HOVER_HEIGHT - g.flight_height;
    int shift = (abs(above) >> 3) * 256 / half_depth;
    if (shift >= FARTHEST_ON_SCREEN)
        return false;
    int line = above > 0 ? flight.horizon - 1 - shift : flight.horizon + shift;
    if (line < UP)
        return false;
    seen->y = (u8)(line - UP);
    seen->size = 7 - (half_depth >> 5);
    return true;
}

/* The flight is right at the hovering thing and high enough. */
static bool at_hover(const HoverSight *seen)
{
    enum { NEAR = 64, HIGH = 0xB8 };

    return seen->away_x >= -NEAR && seen->away_x < NEAR && seen->away_y >= -NEAR && seen->away_y < NEAR &&
           g.flight_height >= HIGH;
}

/* A piece of the hovering thing. */
typedef struct HoverPiece {
    s8 down, across;
    u16le look;
} HoverPiece;

/*
 * @routine C2:B247 FlightHoverPieces
 * WHAT IT DOES: Puts the pieces of a picture into the sprites; gives the next free one. Those that would leave the screen
 * are left out.
 */
static int put_pieces(const HoverPiece *piece, int count, u8 x, u8 y, int sprite)
{
    enum { PLACES = 256 };

    for (; count > 0; count--, piece++) {
        int across = x + piece->across;
        int down = y + piece->down;
        if (across < 0 || across >= PLACES || down < 0 || down >= PLACES)
            continue;
        g.sprites[sprite].x = (s16)across;
        g.sprites[sprite].y = sprite_line((u8)down);
        g.sprites[sprite].look = piece->look;
        sprite++;
    }
    return sprite;
}

/*
 * @routine C2:B10A FlightHoverUpdate
 * WHAT IT DOES: Moves and draws the hovering thing, and lets the flight enter it.
 * HOW: The distance picks one of eight pictures. While the flight is at it, the creature is lifted higher and higher; after
 * that it is hidden and a count begins, and when that has gone round, the game goes on in the square of the world the
 * thing leads to. Meanwhile a second picture is drawn above the first, that moves away as the count grows; from its
 * half on the screen goes dark too. The compass calls it only in the slanted view.
 */
int FlightHoverUpdate(int sprite)
{
    enum { LIFTED = 0x5B, ENTERED = 0xFF, HALF_IN = 0x80, BLINK_PIECES = 2 };

    if (g.flight_by_itself || !(g.flight_kind & FLIGHT_HOVERING))
        return sprite;
    drift();

    HoverSight seen;
    if (!project(&seen)) {
        flight.hover_in_sight = false;
        flight.entering = 0;
        if (flight.lift != 0)
            flight.lift--;
        return sprite;
    }

    if (!at_hover(&seen)) {
        if (flight.lift != 0)
            flight.lift--;
    } else if (flight.lift < LIFTED) {
        flight.lift++;
    } else if (flight.entering < ENTERED) {
        flight.entering++;
    } else {
        g.map_arrival_kind = ARRIVAL_LANDING;
        g.flight_from_above = true;
        FlightEnterSquare(SQUARE_INSIDE);
        return sprite;
    }

    flight.hover_in_sight = true;

    const u8 *shown = data_at(SET_HOVER_PICTURES, data.flight_hover_pictures[seen.size]);
    sprite = put_pieces((const HoverPiece *)(shown + 1), shown[0], seen.x, seen.y, sprite);
    if (flight.entering == 0)
        return sprite;

    int away = flight.entering;
    if (away >= HALF_IN) {
        g.screen_brightness = (away >> 3 & 0x0F) ^ 0x0F;
        away = HALF_IN - 1;
    }
    u8 line = (u8)((away * 2 * (seen.y + 32) >> 8) - 28);
    shown = data_at(SET_HOVER_PICTURES, data.flight_hover_blinks[g.frame_counter >> 2 & 3]);
    return put_pieces((const HoverPiece *)shown, BLINK_PIECES, seen.x, line, sprite);
}

/*
 * @routine C2:B75E FlightHoverLoad
 * WHAT IT DOES: Loads the tiles and the colours of the hovering thing.
 * HOW: The colours are 113 to 127 of the sprites'. Of the flights that go by themselves only the ones in circles need them.
 */
void FlightHoverLoad(void)
{
    enum { FIRST_TILE = 0x180, TILES = 16, FIRST_COLOUR = 113, COLOURS = 15 };

    if (g.flight_by_itself && !(g.flight_kind & FLIGHT_CIRCLES))
        return;
    video_tiles(TILES_SPRITES, FIRST_TILE, data.flight_hover_tiles, TILES);
    for (int i = 0; i < COLOURS; i++)
        g.sprite_palettes[FIRST_COLOUR + i] = data.flight_hover_colours[i];
}
