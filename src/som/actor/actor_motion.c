/* Moving an actor by its speed, with walls and characters in the way. */
#include "som.h"

/* Whether the actor may not stand where it is now: a wall there, or a character. */
static struct r_x16_c is_blocked(u16 self)
{
    struct r_x16_c wall = ActorTouchesWall(self);

    return wall.c ? wall : ActorTouchesHero(wall.x);
}

/* Adds a word to a place. */
static void add_to(u32 place, u32 step)
{
    u16 now = rd16(place);

    wr16(place, (u16)(now + rd16(step)));
}

/* Takes a word from a place. */
static void take_from(u32 place, u32 step)
{
    u16 now = rd16(place);

    wr16(place, (u16)(now - rd16(step)));
}

/* Adds a speed with its fraction: `whole` and `part` are the place, `fast` and `fast_part` the speed. */
static void add_with_part(u32 part, u32 whole, u32 fast_part, u32 fast)
{
    bool carry = false;
    u16 now = rd16(part);

    wr16(part, add16(now, rd16(fast_part), &carry));
    now = rd16(whole);
    wr16(whole, add16(now, rd16(fast), &carry));
}

/* Takes a speed with its fraction back again. */
static void take_with_part(u32 part, u32 whole, u32 fast_part, u32 fast)
{
    bool carry = true;
    u16 now = rd16(part);

    wr16(part, sub16(now, rd16(fast_part), &carry));
    now = rd16(whole);
    wr16(whole, sub16(now, rd16(fast), &carry));
}

/*
 * @routine C2:36BC ActorMoveWhole
 * WHAT IT DOES: Moves an actor by its speed in whole dots and lets it slide along what is in its way.
 * HOW: First across, then down. If a wall or a character is there the step is taken back and a routine tries
 * to move the actor a little along the other axis.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void ActorMoveWhole(u16 self)
{
    struct r_x16_c barred;

    add_to(actor_map_x + self, actor_speed_x + self);
    barred = is_blocked(self);
    self = barred.x;
    if (barred.c) {
        take_from(actor_map_x + self, actor_speed_x + self);
        self = ActorSlideDown(self);
    }
    add_to(actor_map_y + self, actor_speed_y + self);
    barred = is_blocked(self);
    if (barred.c) {
        self = barred.x;
        take_from(actor_map_y + self, actor_speed_y + self);
        (void)ActorSlideAcross(self);
    }
}

/*
 * @routine C2:36FF ActorMoveFine
 * WHAT IT DOES: Moves an actor by its speed, fractions of a dot too, and lets it slide along what is in its
 * way.
 * HOW: As the move in whole dots, with places and speeds of two words, the fraction and the whole number.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void ActorMoveFine(u16 self)
{
    struct r_x16_c barred;

    add_with_part(actor_x_part + self, actor_map_x + self, actor_speed_x_part + self, actor_speed_x + self);
    barred = is_blocked(self);
    self = barred.x;
    if (barred.c) {
        take_with_part(actor_x_part + self, actor_map_x + self, actor_speed_x_part + self, actor_speed_x + self);
        self = ActorSlideDown(self);
    }
    add_with_part(actor_y_part + self, actor_map_y + self, actor_speed_y_part + self, actor_speed_y + self);
    barred = is_blocked(self);
    if (barred.c) {
        self = barred.x;
        take_with_part(actor_y_part + self, actor_map_y + self, actor_speed_y_part + self, actor_speed_y + self);
        (void)ActorSlideAcross(self);
    }
}

/*
 * @routine C2:3F4C ActorMoveFree
 * WHAT IT DOES: Moves an actor by its speed in whole dots, through everything.
 * HOW: The ground under it is still looked up, but what is found does not stop it.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void ActorMoveFree(u16 self)
{
    add_to(actor_map_x + self, actor_speed_x + self);
    add_to(actor_map_y + self, actor_speed_y + self);
    (void)ActorTouchesWall(self);
}
