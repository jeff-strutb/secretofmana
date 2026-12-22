/* The flight: the creature seen from straight above, low over the ground. */
#include "engine/flight_parts.h"

#include "data/data.h"

/*
 * @routine C0:9FFF FlightDrawAbovePart
 * WHAT IT DOES: Draws a part of the creature at its place, seen from above.
 * HOW: Here the swing moves the part from side to side, the other way round in a turn to the left. Its height on the screen
 * is fixed. The wide pictures are tilted while it turns.
 */
static void draw_part(CreaturePart part, const u8 *picture, int across, int down)
{
    enum { LINE = 0x70 };

    int shift = data.creature_part_shifts[flight.swings[part]];
    int tilt = 0;
    if (!flight.from_front && flight.turn != TURN_NONE) {
        tilt = flight.turn == TURN_LEFT ? -1 : 1;
        shift *= tilt;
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
    draw_part(PART_FIRST, FlightPartPicture(data.creature_first_part_above[view]), -8, flight.from_front ? 8 : -32);
}

/* @routine C0:9F68 FlightDrawFourthFromAbove */
static void draw_fourth(FlightView view)
{
    draw_part(PART_FOURTH, FlightPartPicture(data.creature_fourth_part_above[view]), -4, flight.from_front ? -16 : 8);
}

/* @routine C0:9F81 FlightDrawFifthFromAbove */
static void draw_fifth(FlightView view)
{
    const u8 *picture = FlightPartPicture(data.creature_fifth_part_above[view]);
    if (flight.from_front)
        draw_part(PART_FIFTH, picture, -4, -20);
    else
        draw_part(PART_FIFTH, picture, -4 + lean(1), 12);
}

/* @routine C0:9FA6 FlightDrawSecondFromAbove */
static void draw_second(FlightView view)
{
    const u8 *picture = FlightPartPictureOf(data.creature_second_part_above[view], FlightWingPicture());
    if (flight.from_front)
        draw_part(PART_SECOND, picture, -16, 0);
    else
        draw_part(PART_SECOND, picture, -16 + lean(1), -16);
}

/*
 * @routine C0:9FD3 FlightDrawThirdFromAbove
 * WHAT IT DOES: Draws the third part: with up or down held two pictures in turn, else the second one stays.
 */
static void draw_third(FlightView view)
{
    int number = g.pads_held[0] & (BUTTON_UP | BUTTON_DOWN) ? FlightWingPicture() : 1;
    draw_part(PART_THIRD, FlightPartPictureOf(data.creature_third_part_above[view], number), -16, flight.from_front ? -12 : -4);
}

/*
 * @routine C0:A02C FlightDrawLastFromAbove
 * WHAT IT DOES: Draws the last part: three pictures, chosen by its own swing.
 */
static void draw_last(FlightView view)
{
    int number = data.creature_last_frames_above[flight.swings[PART_LAST]];
    const u8 *picture = FlightPartPictureOf(data.creature_last_part_above[view], number);
    if (flight.from_front)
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
