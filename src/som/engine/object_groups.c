/* Animating the objects behind the heroes, a third of them in each frame. */
#include "som.h"

/* On a map with fights there are three enemies, one a frame; on others nine objects,
   three a frame. */
struct third { u16 enemy; u16 first; u16 second; u16 last; u16 test_place; };

static struct r_a16_x8_y16 animate_third(u16 a, u16 y, struct third who)
{
    walk_test_place = who.test_place;
    if (rd8(map_has_fights) & 0x80) {
        walk_test_place -= 2;       /* ObjectAnimateEnemy is one call more */
        struct r_a16_x8_y8 done = ObjectAnimateEnemy(a, who.enemy, y);
        return (struct r_a16_x8_y16){ done.a, done.x, done.y };
    }
    struct r_a16_x8_y16 done = ObjectAnimatePeaceful(a, who.first, y);
    done = ObjectAnimatePeaceful(done.a, who.second, done.y);
    return ObjectAnimatePeaceful(done.a, who.last, done.y);
}

/*
 * @routine C0:FC8C ObjectAnimateFirstThird
 * WHAT IT DOES: Animates the first enemy, or on a map without fights the first three
 * objects behind the heroes.
 * HOW: Bit 7 of $ED tells the two apart. Work RAM is the data bank for the calls.
 * WAITS: no.
 * Entry: y only handed on. Exit: the low byte of x as the last call leaves it.
 */
u8 ObjectAnimateFirstThird(u16 y)
{
    return animate_third(0x007E, y, (struct third){ 0x600, 0x600, 0x800, 0xA00, 0x0259 }).x;
}

/*
 * @routine C0:FCB5 ObjectAnimateSecondThird
 * WHAT IT DOES: Animates the second enemy, or on a map without fights the next three
 * objects.
 * HOW: As for the first third.
 * WAITS: no.
 * Entry: y only handed on. Exit: nothing.
 */
void ObjectAnimateSecondThird(u16 y)
{
    (void)animate_third(0x007E, y, (struct third){ 0x800, 0xC00, 0xE00, 0x1000, 0x025B });
}

/*
 * @routine C0:FCDE ObjectAnimateLastThird
 * WHAT IT DOES: Animates the third enemy, or on a map without fights the last three
 * objects.
 * HOW: As for the first third.
 * WAITS: no.
 * Entry: a (high byte) and y only handed on. Exit: a (its high byte is wanted) and y as
 * the last call leaves them.
 */
struct r_a16_y8 ObjectAnimateLastThird(u16 a, u16 y)
{
    struct r_a16_x8_y16 done =
        animate_third(W(HI(a), 0x7E), y, (struct third){ 0xA00, 0x1200, 0x1400, 0x1600, 0x0259 });
    return (struct r_a16_y8){ done.a, LO(done.y) };
}

/*
 * @routine C0:FD07 ObjectAnimateEnemy
 * WHAT IT DOES: Animates one enemy and makes the picture it holds.
 * HOW: Beside a boss (bit 7 of $5C) it is the boss's own code that runs, for the whole
 * fight; only an object that casts or is under a spell (bit 7 of its effect) has its
 * second picture made instead.
 * WAITS: as the boss's code does.
 * Entry: a (high byte) and y only handed on, x the record's offset. Exit: a (its high byte
 * is wanted), x and y as the last call leaves them.
 */
struct r_a16_x8_y8 ObjectAnimateEnemy(u16 a, u16 who, u16 y)
{
    if (rd8(boss_flags) & 0x80) {
        u8 effect = rd8(object_effect + who);
        if (effect & 0x80) {
            return ObjectMakeHeldFrame(W(HI(a), effect), who, LO(y));
        }
        return ActorDoorRunAll(y);
    }
    struct r_a16_x8_y16 done = ObjectAnimate(a, who, y);
    return ObjectMakeHeldFrame(done.a, rd16(object_now), LO(done.y));
}

/*
 * @routine C0:FD1F ObjectAnimatePeaceful
 * WHAT IT DOES: Animates one object of a map without fights, which holds nothing.
 * HOW: A jump to the animation of the body.
 * WAITS: no.
 * Entry: a (high byte) and y only handed on, x the record's offset. Exit: as the
 * animation leaves them.
 */
struct r_a16_x8_y16 ObjectAnimatePeaceful(u16 a, u16 who, u16 y)
{
    return ObjectAnimate(a, who, y);
}
