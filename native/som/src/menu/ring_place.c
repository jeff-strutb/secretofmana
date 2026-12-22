/* ring_place.c: places on the ring: from an angle and a radius to a place on the screen. */
#include "menu/ring_place.h"

#include "data/data.h"

enum { QUARTER = 256 };

/*
 * @routine D9:FC73 RingPlaceSine
 * @routine D9:FC74 RingPlaceTimesRadius
 * WHAT IT DOES: The radius times the sine of an angle within a quarter turn, rounded down.
 */
static int times_sine(int part, int radius)
{
    return data.sine_table[part] * radius >> 8;
}

/*
 * @routine D9:FC5C RingPlaceCosine
 * WHAT IT DOES: The radius times the cosine: the sine of what is left to the quarter. At 0 that would be one step past the
 * table, so it is the radius itself.
 */
static int times_cosine(int part, int radius)
{
    return part == 0 ? radius : times_sine(QUARTER - part, radius);
}

/*
 * @routine D9:FC00 RingPlaceOnCircle
 * @routine D9:FC50 RingPlaceGoLeft
 * @routine D9:FC54 RingPlaceGoRight
 * WHAT IT DOES: Works out where on the screen an angle of the ring lies.
 */
RingPoint RingPlaceOnCircle(int angle, int radius, s16 middle_x, s16 middle_y)
{
    int part = angle & (QUARTER - 1);
    int across, down;

    switch (angle >> 8 & 3) {
    case 0:                                     /* from the top to the right */
        across = times_sine(part, radius);
        down = -times_cosine(part, radius);
        break;
    case 1:                                     /* on to the bottom */
        across = times_cosine(part, radius);
        down = times_sine(part, radius);
        break;
    case 2:                                     /* on to the left */
        across = -times_sine(part, radius);
        down = times_cosine(part, radius);
        break;
    default:                                    /* and back to the top */
        across = -times_cosine(part, radius);
        down = -times_sine(part, radius);
        break;
    }
    return (RingPoint){ (s16)(middle_x + across), (s16)(middle_y + down) };
}
