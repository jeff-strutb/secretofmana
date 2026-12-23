/* The flight: the flying creature, put together from sprites frame by frame, seen along its flight. */
#include "engine/flight_parts.h"

#include "data/data.h"
#include "engine/flight_shows.h"

enum { FLYER_SPRITES = 64 };            /* the first half of the sprites is the flyer's */

/* In a "New Game +" the body turns when the head has moved to that side, and not before, which would stretch the neck. */
static FlightView view_by_head(void)
{
    enum { LEFT_BELOW = 0x7B, RIGHT_FROM = 0x85 };
    const u8 head = flight.places[PART_FIRST];

    return head < LEFT_BELOW ? VIEW_TURNS_LEFT : head >= RIGHT_FROM ? VIEW_TURNS_RIGHT : VIEW_AHEAD;
}

FlightView FlightCreatureView(void)
{
    if (FlightSeenFromFront())
        return VIEW_FROM_FRONT;
    if (plus(PLUS_ENHANCED_WORLD_MAP) && !g.flight_from_above)
        return view_by_head();
    switch (flight.turn) {
    case TURN_LEFT: return VIEW_TURNS_LEFT;
    case TURN_RIGHT: return VIEW_TURNS_RIGHT;
    default: return VIEW_AHEAD;
    }
}

const u8 *FlightPartPicture(u16 link)
{
    return data_at(SET_CREATURE_PICTURES, link);
}

const u8 *FlightPartPictureOf(u16 list, int number)
{
    const u16le *pictures = (const u16le *)data_at(SET_CREATURE_PICTURES, list);
    return FlightPartPicture(pictures[number]);
}

int FlightWingPicture(void)
{
    return g.frame_counter >> 3 & 1;
}

/*
 * @routine C0:9DE9 FlightHideRestOfSprites
 * WHAT IT DOES: Hides the sprites that were not used this time, up to the 64th.
 */
void FlightHideRestOfSprites(void)
{
    for (int i = g.sprite_next; i < FLYER_SPRITES; i++) {
        g.sprites[i].x = 0xFF;
        g.sprites[i].y = SPRITE_OFF;
    }
}

/*
 * @routine C0:9C2B FlightPutSprites
 * WHAT IT DOES: Adds a picture made of small sprites to the sprites.
 * HOW: The first byte is the size, rows in the high digit and columns in the low one; a word of tile and look for
 * each sprite follows, row by row, 8 dots apart. A picture of four columns is tilted: each column is that much
 * lower than the one before, the third one twice as much, and the whole starts twice the tilt higher.
 */
void FlightPutSprites(const u8 *picture, u8 x, u8 y, int tilt)
{
    enum { TILTED_COLUMNS = 4 };
    static const s8 lower[TILTED_COLUMNS] = { -2, -1, 1, 2 };

    int columns = picture[0] & 0x0F;
    int rows = picture[0] >> 4;
    const u16le *looks = (const u16le *)(picture + 1);

    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            int down = columns == TILTED_COLUMNS ? tilt * lower[column] : 0;
            Sprite *sprite = &g.sprites[g.sprite_next++];
            sprite->x = (u8)(x + column * 8);
            sprite->y = sprite_line((u8)(y + row * 8 + down));
            sprite->look = *looks++;
            sprite->large = false;
        }
    }
}

/*
 * @routine C0:9BBD FlightDrawPart
 * WHAT IT DOES: Draws a part of the creature at its place, seen along the flight.
 * HOW: The part's swing gives the height; near the hovering thing all is lifted. The part's place across is used as
 * it is, or, from the front, at half its distance from the middle.
 */
static void draw_part(CreaturePart part, const u8 *picture, int across, int down)
{
    enum { MIDDLE_X = 0x80, LINE = 0x50 };

    int x = flight.places[part];
    if (flight.from_front)
        x = MIDDLE_X + ((x - MIDDLE_X) >> 1);
    int y = LINE + data.creature_part_heights[flight.swings[part]] - flight.lift;
    FlightPutSprites(picture, (u8)(x + across), (u8)(y + down), 0);
}

/* @routine C0:9B4B FlightDrawPartFirst */
static void draw_first(FlightView view)
{
    draw_part(PART_FIRST, FlightPartPicture(data.creature_first_part_views[view]), -12, -16);
}

/* @routine C0:9B5B FlightDrawPartFourth */
static void draw_fourth(FlightView view)
{
    draw_part(PART_FOURTH, FlightPartPicture(data.creature_fourth_part_views[view]), -8, -8);
}

/* @routine C0:9B6B FlightDrawPartFifth */
static void draw_fifth(FlightView view)
{
    draw_part(PART_FIFTH, FlightPartPicture(data.creature_fifth_part_views[view]), -8, -8);
}

/*
 * @routine C0:9B7B FlightDrawPartSecond
 * WHAT IT DOES: Draws the second part: two pictures, taken in turn for eight frames each. From the front it is a
 * little higher.
 */
static void draw_second(FlightView view)
{
    draw_part(PART_SECOND, FlightPartPictureOf(data.creature_second_part_views[view], FlightWingPicture()),
              -16, flight.from_front ? -16 : -10);
}

/*
 * @routine C0:9B9A FlightDrawPartThird
 * WHAT IT DOES: Draws the third part: with up or down held two pictures in turn, else the second one stays.
 */
static void draw_third(FlightView view)
{
    int number = FlightGoHeld() != 0 ? FlightWingPicture() : 1;
    draw_part(PART_THIRD, FlightPartPictureOf(data.creature_third_part_views[view], number), -16, -16);
}

/*
 * @routine C0:9BEE FlightDrawPartLast
 * WHAT IT DOES: Draws the last part: three pictures, chosen by its own swing; the first is held higher.
 */
static void draw_last(FlightView view)
{
    int number = data.creature_last_part_frames[flight.swings[PART_LAST]];
    draw_part(PART_LAST, FlightPartPictureOf(data.creature_last_part_views[view], number), -4, number == 0 ? -12 : -4);
}

/*
 * @routine C0:9D0A FlightMoveParts
 * WHAT IT DOES: Moves the creature's parts towards their goals and lets them swing.
 * HOW: Each goes at most 2 dots a frame. The swings go on every fourth frame with up or down held, else every
 * sixth: the first part's counts up, the others' down.
 */
static void move_parts(void)
{
    enum { MOST = 2, SWINGS = 16 };

    for (int part = 0; part < CREATURE_PARTS; part++) {
        int away = flight.goals[part] - flight.places[part];
        if (away > MOST)
            away = MOST;
        else if (away < -MOST)
            away = -MOST;
        flight.places[part] = (u8)(flight.places[part] + away);
    }

    int pace = FlightGoHeld() != 0 ? 4 : 6;
    if ((g.frame_counter & 0xFF) % pace != 0)
        return;
    flight.swings[PART_FIRST] = (flight.swings[PART_FIRST] + 1) % SWINGS;
    for (int part = PART_SECOND; part < CREATURE_PARTS; part++)
        flight.swings[part] = (flight.swings[part] + SWINGS - 1) % SWINGS;
}

/*
 * @routine C0:9D67 FlightPlaceParts
 * WHAT IT DOES: Puts the creature's parts at their goals at once.
 */
void FlightPlaceParts(void)
{
    FlightAimParts();
    for (int part = 0; part < CREATURE_PARTS; part++)
        flight.places[part] = flight.goals[part];
}

/*
 * @routine C0:9D78 FlightAimParts
 * WHAT IT DOES: Sets the goals of the creature's parts for the turn it makes.
 * HOW: A table has six places each for straight on, for the turn to the right and for that to the left, and the same three
 * again for the view from above, where the parts go there at once. Seen from the front the two turns change places.
 */
void FlightAimParts(void)
{
    enum { ROW_AHEAD, ROW_RIGHT, ROW_LEFT, ROWS_FROM_ABOVE };

    int row = ROW_AHEAD;
    if (flight.aimed_turn != TURN_NONE)
        row = (flight.aimed_turn == TURN_LEFT) != flight.from_front ? ROW_LEFT : ROW_RIGHT;
    if (g.flight_from_above)
        row += ROWS_FROM_ABOVE;
    for (int part = 0; part < CREATURE_PARTS; part++) {
        flight.goals[part] = data.creature_part_goals[row * CREATURE_PARTS + part];
        if (g.flight_from_above)
            flight.places[part] = flight.goals[part];
    }
}

/*
 * @routine C0:9CAB FlightClearSprites
 * @routine C0:9CEF FlightCreatureSetUp
 * WHAT IT DOES: Makes the creature ready at the start of a flight: no sprites, its parts at their places, and
 * swings one after the other, so that a wave runs through the body.
 */
void FlightCreatureSetUp(void)
{
    for (int i = 0; i < SPRITES; i++)
        g.sprites[i] = (Sprite){ .x = 0xFF, .y = SPRITE_OFF };
    video_sprites(g.sprites);
    g.sprite_next = 0;
    FlightPlaceParts();
    for (int part = 0; part < CREATURE_PARTS; part++)
        flight.swings[part] = data.creature_first_swings[part];
    flight.turn = TURN_NONE;
    flight.aimed_turn = TURN_NONE;
}

/* Seen along the flight: half of the parts in odd frames and half in even ones. The frame that starts takes the
   first sprites, the other goes on behind them and hides those left over. */
static void draw_along(void)
{
    FlightView view = FlightCreatureView();
    bool odd = g.frame_counter & 1;

    if (flight.from_front) {
        if (odd) {
            g.sprite_next = 0;
            draw_first(view);
            draw_second(view);
        } else {
            draw_third(view);
            draw_fourth(view);
            draw_fifth(view);
            draw_last(view);
            FlightHideRestOfSprites();
        }
    } else if (odd) {
        draw_second(view);
        draw_first(view);
        FlightHideRestOfSprites();
    } else {
        g.sprite_next = 0;
        draw_last(view);
        draw_fifth(view);
        draw_fourth(view);
        draw_third(view);
    }
}

/*
 * @routine C0:9AB8 FlightDrawFlyer
 * WHAT IT DOES: Draws whoever flies: the creature, or the heroes without it. In a flight to a goal nobody is seen.
 */
void FlightDrawFlyer(void)
{
    if (g.flight_by_itself && !(g.flight_kind & FLIGHT_CIRCLES)) {
        if (!(g.flight_kind & FLIGHT_TO_GOAL))
            FlightDrawHeroes();
        return;
    }
    if (flight.entering != 0) {
        g.sprite_next = 0;
        FlightHideRestOfSprites();
        return;
    }
    if (flight.turn != flight.aimed_turn) {
        flight.aimed_turn = flight.turn;
        FlightAimParts();
    } else {
        move_parts();
    }
    if (g.flight_from_above)
        FlightDrawFromAbove();
    else
        draw_along();
}
