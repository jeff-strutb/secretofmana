/* actor_measure.c: questions a big enemy's routine asks: was it struck, how far and where is a character, how is it itself. */
#include "actor/actor_aim.h"

#include "actor/actor_math.h"
#include "sprite/script_run.h"

/*
 * @routine C2:0501 ActorWasStruck
 * WHAT IT DOES: Tells whether an actor was struck since it was last asked, or has fallen, which leaves the mark alone.
 */
bool ActorWasStruck(Actor *a)
{
    enum { STRUCK = 0x01 };

    if (a->condition & AILMENT_DEAD)
        return true;
    if (!(a->boss.struck_marks & STRUCK))
        return false;
    a->boss.struck_marks &= (u8)~STRUCK;
    return true;
}

/*
 * @routine C2:051C ActorTakeSecondMark
 * WHAT IT DOES: Tells whether an actor's second mark is set, and clears it.
 */
bool ActorTakeSecondMark(Actor *a)
{
    bool was_set = a->boss.second_mark != 0;

    a->boss.second_mark = 0;
    return was_set;
}

/*
 * @routine C2:08E3 ActorDistanceToHero
 * @routine C2:08F1 ActorDistanceToRecord
 * WHAT IT DOES: The distance from an actor to a character, across and down added up.
 */
int ActorDistanceToHero(const Actor *a, int hero)
{
    int across = (s16)(whole(a->boss.place_x) - g.actors[hero].x);
    int down = (s16)(whole(a->boss.place_y) - g.actors[hero].y);

    return (across < 0 ? -across : across) + (down < 0 ? -down : down);
}

/*
 * @routine C2:08D9 ActorDistanceSteps
 * WHAT IT DOES: The same distance in steps of 16 dots.
 */
int ActorDistanceSteps(const Actor *a, int hero)
{
    return ActorDistanceToHero(a, hero) >> 4;
}

/*
 * @routine C2:08BC ActorNearnessOfHero
 * WHAT IT DOES: How near a character is, from 0 near to 4 far: the steps of 16 dots less one, kept between the two.
 */
int ActorNearnessOfHero(const Actor *a, int hero)
{
    enum { FAR = 4 };
    int steps = ActorDistanceSteps(a, hero);

    if (steps == 0)
        return 0;
    return steps - 1 < FAR ? steps - 1 : FAR;
}

/*
 * @routine C2:091D ActorHeroDirection4
 * WHAT IT DOES: In which of 4 directions a character is seen from an actor.
 */
int ActorHeroDirection4(const Actor *a, int hero)
{
    return ActorDirectionOf4(whole(a->boss.place_x), whole(a->boss.place_y), g.actors[hero].x, g.actors[hero].y);
}

/*
 * @routine C2:0941 ActorHeroDirection8
 * WHAT IT DOES: The same, out of 8.
 */
int ActorHeroDirection8(const Actor *a, int hero)
{
    return ActorDirectionOf8(whole(a->boss.place_x), whole(a->boss.place_y), g.actors[hero].x, g.actors[hero].y);
}

/*
 * @routine C2:0965 ActorHeroDirection256
 * WHAT IT DOES: The same, out of 256.
 */
int ActorHeroDirection256(const Actor *a, int hero)
{
    return ActorDirectionOf256(whole(a->boss.place_x), whole(a->boss.place_y), g.actors[hero].x, g.actors[hero].y);
}

/*
 * @routine C2:09B4 ActorOwnLoss
 * WHAT IT DOES: How badly off an actor is: 1 while it has more than half its hit points, up to 4; 0 if it has fallen.
 * HOW: How many times its full hit points hold what it has left. One whose hit points are gone has not fallen as long as its
 * death waits for something else that is done with it. The original then divides by 0, which leaves the number that the
 * actors' arithmetic worked out last.
 */
int ActorOwnLoss(const Actor *a)
{
    enum { MOST = 4 };
    int times;

    if (a->condition & AILMENT_DEAD)
        return 0;
    if (a->hit_points != 0) {
        times = a->hit_points_most / a->hit_points;
        walk_on_mark_low((u32)times);
    } else {
        times = walk_on_marks[MARK_PRODUCT_LOW] << 8 | walk_on_marks[MARK_PRODUCT_REST];
    }
    return times < MOST ? times : MOST;
}
