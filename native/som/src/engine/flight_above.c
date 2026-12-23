/* The flight: the creature seen from straight above, low over the ground. */
#include "engine/flight_parts.h"

#include "data/data.h"

bool FlightSeenFromFront(void)
{
    return flight.from_front && !(plus(PLUS_ENHANCED_WORLD_MAP) && g.flight_from_above);
}

/* The same picture as FlightPutSprites', turned round by half a circle: from its last dot on, and both ways the other way round. */
static void put_turned_round(const u8 *picture, int x, int y, int tilt)
{
    enum { TILTED_COLUMNS = 4, DOTS = 8, TURNED = 0xC000 };
    static const s8 higher[TILTED_COLUMNS] = { 2, 1, -1, -2 };
    const int columns = picture[0] & 0x0F, rows = picture[0] >> 4;
    const u16le *looks = (const u16le *)(const void *)(picture + 1);

    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            const int up = columns == TILTED_COLUMNS ? tilt * higher[column] : 0;
            Sprite *sprite = &g.sprites[g.sprite_next++];

            sprite->x = (u8)(x - DOTS - column * DOTS);
            sprite->y = sprite_line((u8)(y - DOTS - row * DOTS + up));
            sprite->look = *looks++ ^ TURNED;
            sprite->large = false;
        }
    }
}

/*
 * @routine C0:9FFF FlightDrawAbovePart
 * WHAT IT DOES: Draws a part of the creature at its place, seen from above.
 * HOW: Here the swing moves the part from side to side, the other way round in a turn to the left. Its height on the screen
 * is fixed. The wide pictures are tilted while it turns. Backwards in a "New Game +" all of it is turned round.
 */
static void draw_part(CreaturePart part, const u8 *picture, int across, int down)
{
    enum { LINE = 0x70 };

    int shift = data.creature_part_shifts[flight.swings[part]];
    int tilt = 0;
    if (!FlightSeenFromFront() && flight.turn != TURN_NONE) {
        tilt = flight.turn == TURN_LEFT ? -1 : 1;
        shift *= tilt;
    }
    if (flight.from_front && !FlightSeenFromFront()) {
        put_turned_round(picture, flight.places[part] - shift - across, LINE - down, tilt);
        return;
    }
    FlightPutSprites(picture, (u8)(flight.places[part] + shift + across), (u8)(LINE + down), tilt);
}

/* How far a part goes to the side while the creature turns. */
static int lean(int by)
{
    return flight.turn == TURN_LEFT ? -by : flight.turn == TURN_RIGHT ? by : 0;
}

/*
 * @routine C0:9F4E FlightDrawFirstFromAbove
 * WHAT IT DOES: Draws the first part. All parts lie the other way round when the creature comes towards the viewer.
 */
static void draw_first(FlightView view)
{
    draw_part(PART_FIRST, FlightPartPicture(data.creature_first_part_above[view]), -8, FlightSeenFromFront() ? 8 : -32);
}

/* @routine C0:9F68 FlightDrawFourthFromAbove */
static void draw_fourth(FlightView view)
{
    draw_part(PART_FOURTH, FlightPartPicture(data.creature_fourth_part_above[view]), -4, FlightSeenFromFront() ? -16 : 8);
}

/* @routine C0:9F81 FlightDrawFifthFromAbove */
static void draw_fifth(FlightView view)
{
    const u8 *picture = FlightPartPicture(data.creature_fifth_part_above[view]);
    if (FlightSeenFromFront())
        draw_part(PART_FIFTH, picture, -4, -20);
    else
        draw_part(PART_FIFTH, picture, -4 + lean(1), 12);
}

/* @routine C0:9FA6 FlightDrawSecondFromAbove */
static void draw_second(FlightView view)
{
    const u8 *picture = FlightPartPictureOf(data.creature_second_part_above[view], FlightWingPicture());
    if (FlightSeenFromFront())
        draw_part(PART_SECOND, picture, -16, 0);
    else
        draw_part(PART_SECOND, picture, -16 + lean(1), -16);
}

/*
 * @routine C0:9FD3 FlightDrawThirdFromAbove
 * WHAT IT DOES: Draws the third part: while it is asked to go on two pictures in turn, else the second one stays.
 */
static void draw_third(FlightView view)
{
    int number = FlightGoHeld() != 0 ? FlightWingPicture() : 1;
    draw_part(PART_THIRD, FlightPartPictureOf(data.creature_third_part_above[view], number), -16, FlightSeenFromFront() ? -12 : -4);
}

/*
 * @routine C0:A02C FlightDrawLastFromAbove
 * WHAT IT DOES: Draws the last part: three pictures, chosen by its own swing.
 */
static void draw_last(FlightView view)
{
    int number = data.creature_last_frames_above[flight.swings[PART_LAST]];
    const u8 *picture = FlightPartPictureOf(data.creature_last_part_above[view], number);
    if (FlightSeenFromFront())
        draw_part(PART_LAST, picture, -4, -24);
    else
        draw_part(PART_LAST, picture, -4 + lean(2), 16);
}

/*
 * @routine C0:9F02 FlightDrawFromAbove
 * WHAT IT DOES: Draws the creature seen from straight above.
 * HOW: Half of the parts in even frames, which take the first sprites, and half in odd ones, which hide those left over.
 */
void FlightDrawFromAbove(void)
{
    FlightView view = FlightCreatureView();

    if (g.frame_counter & 1) {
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
