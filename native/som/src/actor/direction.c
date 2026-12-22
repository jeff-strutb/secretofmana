/* direction.c: the direction from one place to another, in 4, 8 or 256 parts of a turn. */
#include "actor/actor_math.h"

#include "sprite/script_run.h"

typedef struct Way {
    int quarter;                /* of the turn: 0 right and down, 1 left and down, 2 left and up, 3 right and up */
    int across, down;           /* how far, without a sign */
} Way;

/*
 * @routine C2:2EA0 ActorDirectionWay
 * @routine C2:2EAF ActorDirectionQuarter
 * @routine C2:2ECC ActorDirectionLengths
 * WHAT IT DOES: The way from one place to another: which quarter of the turn it lies in, and how far it goes each way.
 */
static Way way_between(int from_x, int from_y, int to_x, int to_y)
{
    int across = (s16)(to_x - from_x);
    int down = (s16)(to_y - from_y);
    Way way;

    if (down >= 0)
        way.quarter = across < 0 ? 1 : 0;
    else
        way.quarter = across < 0 ? 2 : 3;
    way.across = across < 0 ? -across : across;
    way.down = down < 0 ? -down : down;
    return way;
}

/*
 * @routine C2:2E2A ActorDirectionOf4
 * @routine C2:2EE3 ActorDirectionPartOf2
 * WHAT IT DOES: Direction to a place, one of four: 0 right, 1 down, 2 left, 3 up.
 * HOW: The quarter, plus one if the way is nearer to the quarter's far edge.
 */
int ActorDirectionOf4(int from_x, int from_y, int to_x, int to_y)
{
    Way way = way_between(from_x, from_y, to_x, to_y);
    int part = way.down >= way.across ? 0 : 1;

    if ((way.quarter & 1) == 0)
        part = 1 - part;
    walk_on_mark_low((u16)from_x);
    return (way.quarter + part) & 3;
}

/*
 * @routine C2:2E50 ActorDirectionOf8
 * @routine C2:2EF4 ActorDirectionPartOf3
 * WHAT IT DOES: Direction to a place, one of eight: 0 right, 2 down, 4 left, 6 up, and the odd ones between them.
 * HOW: Twice the quarter, plus 0 to 2: near its first edge, in its middle or near its far edge. Near an edge is a way that
 * goes at least twice as far along it as away from it.
 */
int ActorDirectionOf8(int from_x, int from_y, int to_x, int to_y)
{
    Way way = way_between(from_x, from_y, to_x, to_y);
    int part;

    if (way.down / 2 >= way.across) {
        part = 0;
        walk_on_mark_low((u16)from_x);
    } else {
        part = way.across / 2 >= way.down ? 2 : 1;
        walk_on_mark_low((u32)way.across / 2);
    }
    if ((way.quarter & 1) == 0)
        part = 2 - part;
    return (way.quarter * 2 + part) & 7;
}

/*
 * @routine C2:2E77 ActorDirectionOf256
 * @routine C2:2F1A ActorDirectionPartOf64
 * WHAT IT DOES: Direction to a place, one of 256: 0 right, 64 down, 128 left, 192 up.
 * HOW: How often the shorter way goes into the longer one, 31 at most, is taken from the middle of the quarter when the
 * way is flat and added when it is steep: coarse near the slant, fine near the edges. For a way straight across the
 * original's division by 0 leaves the place across it is seen from as the quotient: from less than 31 dots off the map's
 * left edge the direction is wrong.
 */
int ActorDirectionOf256(int from_x, int from_y, int to_x, int to_y)
{
    enum { MOST_STEPS = 31, QUARTER_LAST = 63 };
    Way way = way_between(from_x, from_y, to_x, to_y);
    int times, part;

    if (way.across >= way.down)
        times = way.down != 0 ? way.across / way.down : (u16)from_x;
    else
        times = way.across != 0 ? way.down / way.across : MOST_STEPS;
    if (times > MOST_STEPS)
        times = MOST_STEPS;
    part = way.across >= way.down ? MOST_STEPS - times : MOST_STEPS + times;
    if (way.quarter & 1)
        part = QUARTER_LAST - part;
    walk_on_mark_low((u32)times);
    return way.quarter * 64 + part;
}
