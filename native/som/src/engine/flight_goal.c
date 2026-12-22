/* The flights that go by themselves: finding the way to the goal, and a picture uncovered dot by dot. */
#include "engine/flight.h"

#include "data/data.h"

/*
 * @routine C0:8FF3 FlightUncoverByte
 * WHAT IT DOES: Lets one more dot of the ground come out of the mist.
 * HOW: The place goes on by 45 each time and comes round at 1024. As 45 is odd every dot has its turn once in 1024
 * calls, scattered over the 16 tiles.
 */
void FlightUncoverByte(void)
{
    enum { ON = 45 };

    u16 at = (u16)((g.flight_show.uncovered_at + ON) % COUNT(g.flight_ground_shown));
    g.flight_show.uncovered_at = at;
    g.flight_ground_shown[at] = g.flight_ground_hidden[at];
}

/*
 * @routine C0:900A FlightHeadToGoal
 * WHAT IT DOES: Finds the heading to a goal that lies a given way off.
 * HOW: The distances change places in every second quarter of the circle. Both are halved until they fit a byte, the
 * smaller is divided by the larger in sixteenths, and a table of 17 angles gives the heading within the eighth; past
 * the eighth it is counted from the other side. Two distances of 0 count as equal.
 */
u16 FlightHeadToGoal(u16 across, u16 down, int quarter)
{
    enum { BYTE = 0x100, EQUAL = 16 };

    u16 smaller = quarter & 1 ? down : across;
    u16 larger = quarter & 1 ? across : down;
    while (smaller >= BYTE || larger >= BYTE) {
        smaller >>= 1;
        larger >>= 1;
    }
    bool past_eighth = smaller >= larger;
    if (past_eighth) {
        u16 other = smaller;
        smaller = larger;
        larger = other;
    }
    int sixteenths = larger == 0 ? EQUAL : smaller * 16 / larger;
    u8 angle = data.angle_of_ratio[sixteenths];
    if (past_eighth)
        angle ^= 0xFF;
    return (u16)(quarter << 8 | angle);
}
