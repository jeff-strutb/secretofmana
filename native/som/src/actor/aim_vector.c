/* aim_vector.c: the way from one place to another as a length and a step of one dot along it. */
#include "actor/actor_math.h"

#include "sprite/script_run.h"

/*
 * @routine C2:2DF9 ActorSquareRoot
 * WHAT IT DOES: The square root of a number, rounded down.
 */
static u32 square_root(u32 number)
{
    u32 root = 0;

    for (u32 bit = 0x8000; bit != 0; bit >>= 1) {
        u32 more = root | bit;

        if ((uint64_t)more * more <= number)
            root = more;
    }
    return root;
}

/*
 * @routine C2:2F61 ActorAimVector
 * @routine C2:2FCC ActorAimLength
 * WHAT IT DOES: The length of the way between two places, and the step of one dot along it.
 * HOW: The root of the sum of the squares; both ways are divided by it. A way straight up or down needs no root.
 */
AimVector ActorAimVector(int from_x, int from_y, int to_x, int to_y)
{
    int across = (s16)(to_x - from_x);
    int down = (s16)(to_y - from_y);
    AimVector aim;

    if (across == 0) {
        aim.length = down < 0 ? -down : down;
        aim.step_x = 0;
        aim.step_y = down < 0 ? -0x10000 : 0x10000;
        return aim;
    }
    aim.length = (int)square_root((u32)(across * across) + (u32)(down * down));
    aim.step_x = across * 0x10000 / aim.length;
    aim.step_y = down * 0x10000 / aim.length;
    walk_on_mark_word((u32)aim.step_y);
    return aim;
}
