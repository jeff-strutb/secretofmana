/* Places on the ring of the ring menu: from an angle and a radius to a place on the screen. */
#include "som.h"

/*
 * @routine D9:FC00 RingPlaceOnCircle
 * WHAT IT DOES: Works out where on the screen an angle of the ring lies.
 * HOW: $0400 is the full turn, 0 the top, and the angle grows clockwise. The upper two bits of the angle are
 * the quarter, the lower eight the way through it. Radius times sine and radius times cosine are added to
 * the middle or taken from it as the quarter asks: across first, which also changes the word at $186A.
 * WAITS: no.
 * Entry: nothing; angle, middle and radius lie at $1868 to $186E. Exit: A the line, Y the place across.
 */
struct r_a16_y16 RingPlaceOnCircle(void)
{
    struct r_a16_y16 place;
    u16 angle = rd16(ring_place_angle) & 0x03FF;
    u16 part = angle & 0x00FF;
    u16 down;

    switch (angle >> 8) {
    case 0:                                     /* from the top to the right */
        RingPlaceGoRight(RingPlaceSine(part));
        down = (u16)-RingPlaceCosine(part);
        break;
    case 1:                                     /* on to the bottom */
        RingPlaceGoRight(RingPlaceCosine(part));
        down = RingPlaceSine(part);
        break;
    case 2:                                     /* on to the left */
        RingPlaceGoLeft(RingPlaceSine(part));
        down = RingPlaceCosine(part);
        break;
    default:                                    /* and back to the top */
        RingPlaceGoLeft(RingPlaceCosine(part));
        down = (u16)-RingPlaceSine(part);
        break;
    }
    place.a = (u16)(down + rd16(ring_place_y));
    place.y = rd16(ring_place_x);
    return place;
}

/*
 * @routine D9:FC50 RingPlaceGoLeft
 * WHAT IT DOES: Takes a distance from the place across.
 * HOW: Adds it with the other sign.
 * WAITS: no.
 * Entry: the distance. Exit: nothing.
 */
void RingPlaceGoLeft(u16 distance)
{
    RingPlaceGoRight((u16)-distance);
}

/*
 * @routine D9:FC54 RingPlaceGoRight
 * WHAT IT DOES: Adds a distance to the place across.
 * HOW: In the word at $186A, which held the middle until then.
 * WAITS: no.
 * Entry: the distance. Exit: nothing.
 */
void RingPlaceGoRight(u16 distance)
{
    wr16(ring_place_x, (u16)(distance + rd16(ring_place_x)));
}

/*
 * @routine D9:FC5C RingPlaceCosine
 * WHAT IT DOES: The radius times the cosine of an angle within a quarter turn.
 * HOW: The sine of what is left to the quarter. At 0 that would be one step past the table, so the radius
 * itself is handed back.
 * WAITS: no.
 * Entry: the angle, 0 to 255. Exit: the distance.
 */
u16 RingPlaceCosine(u16 part)
{
    if (part != 0) {
        return RingPlaceTimesRadius((u16)-part & 0x00FF);
    }
    return rd16(ring_place_radius) & 0x00FF;
}

/*
 * @routine D9:FC73 RingPlaceSine
 * WHAT IT DOES: The radius times the sine of an angle within a quarter turn.
 * HOW: The multiplication right behind does it.
 * WAITS: no.
 * Entry: the angle, 0 to 255. Exit: the distance.
 */
u16 RingPlaceSine(u16 part)
{
    return RingPlaceTimesRadius(part);
}

/*
 * @routine D9:FC74 RingPlaceTimesRadius
 * WHAT IT DOES: Multiplies the radius by a number of the sine table.
 * HOW: By the hardware; the table counts in parts of 256, so the high byte of the product is the distance.
 * WAITS: no.
 * Entry: the place in the table. Exit: the distance.
 */
u16 RingPlaceTimesRadius(u16 part)
{
    wr8(WRMPYA, rd8(sine_table + part));
    wr8(WRMPYB, rd8(ring_place_radius));
    return rd8(RDMPYH);
}
