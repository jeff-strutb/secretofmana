/* The flight: how strong the haze is, line by line. */
#include "som.h"

/*
 * @routine C2:AFA9 FlightHazeStrength
 * WHAT IT DOES: Works out how strong the haze over the ground is at a distance from the horizon.
 * HOW: The square of the distance divided by 144, both done by the hardware: 64 gives 28, near the most a
 * colour can have.
 * WAITS: no.
 * Entry: the distance. Exit: the strength.
 */
u8 FlightHazeStrength(u8 distance)
{
    wr8(WRMPYA, distance);
    wr8(WRMPYB, distance);
    wr8(WRDIVL, rd8(RDMPYL));
    wr8(WRDIVH, rd8(RDMPYH));
    wr8(WRDIVB, 144);
    return rd8(RDDIVL);
}
