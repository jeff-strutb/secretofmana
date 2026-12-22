/* Moving an actor by its speed when it is up to the caller whether it slides along what is in its way. */
#include "som.h"

enum { NO_SLIDING = 0x0001 };

/* Whether the actor may not stand where it is now: a wall there, or a character. */
static struct r_x16_c is_barred(u16 self)
{
    struct r_x16_c wall = ActorTouchesWall(self);

    return wall.c ? wall : ActorTouchesHero(wall.x);
}

/* Adds a word to a place. */
static void step_on(u32 place, u32 speed)
{
    u16 now = rd16(place);

    wr16(place, (u16)(now + rd16(speed)));
}

/* Takes a word from a place. */
static void step_back(u32 place, u32 speed)
{
    u16 now = rd16(place);

    wr16(place, (u16)(now - rd16(speed)));
}

/* Adds a speed with its fraction. */
static void step_on_fine(u32 part, u32 place, u32 speed_part, u32 speed)
{
    bool carry = false;
    u16 now = rd16(part);

    wr16(part, add16(now, rd16(speed_part), &carry));
    now = rd16(place);
    wr16(place, add16(now, rd16(speed), &carry));
}

/* Takes a speed with its fraction back again. */
static void step_back_fine(u32 part, u32 place, u32 speed_part, u32 speed)
{
    bool carry = true;
    u16 now = rd16(part);

    wr16(part, sub16(now, rd16(speed_part), &carry));
    now = rd16(place);
    wr16(place, sub16(now, rd16(speed), &carry));
}

/*
 * @routine C2:0A47 ActorMoveChoosing
 * WHAT IT DOES: Moves an actor by its speed in whole dots; the caller says whether it slides.
 * HOW: First across, then down. If a wall or a character is there the step is taken back and, unless bit 0 of
 * the order is set, a routine tries to move the actor a little along the other axis.
 * WAITS: no.
 * Entry: order, whose bit 0 forbids sliding; self, the actor's record. Exit: the record.
 */
u16 ActorMoveChoosing(u16 order, u16 self)
{
    struct r_x16_c barred;

    wr16(actor_move_order, order);
    step_on(actor_map_x + self, actor_speed_x + self);
    barred = is_barred(self);
    self = barred.x;
    if (barred.c) {
        step_back(actor_map_x + self, actor_speed_x + self);
        if ((rd16(actor_move_order) & NO_SLIDING) == 0) {
            self = ActorSlideDown(self);
        }
    }
    step_on(actor_map_y + self, actor_speed_y + self);
    barred = is_barred(self);
    self = barred.x;
    if (barred.c) {
        step_back(actor_map_y + self, actor_speed_y + self);
        if ((rd16(actor_move_order) & NO_SLIDING) == 0) {
            self = ActorSlideAcross(self);
        }
    }
    return self;
}

/*
 * @routine C2:0A9A ActorMoveFineUnused
 * WHAT IT DOES: Moves an actor by its speed with fractions of a dot, without any sliding. Nothing calls it.
 * HOW: First across, then down; a step that ends in a wall or a character is taken back. The order is
 * stored but not looked at.
 * WAITS: no.
 * Entry: order, not used; self, the actor's record. Exit: nothing.
 */
void ActorMoveFineUnused(u16 order, u16 self)
{
    struct r_x16_c barred;

    wr16(actor_move_order, order);
    step_on_fine(actor_x_part + self, actor_map_x + self, actor_speed_x_part + self, actor_speed_x + self);
    barred = is_barred(self);
    self = barred.x;
    if (barred.c) {
        step_back_fine(actor_x_part + self, actor_map_x + self, actor_speed_x_part + self, actor_speed_x + self);
    }
    step_on_fine(actor_y_part + self, actor_map_y + self, actor_speed_y_part + self, actor_speed_y + self);
    barred = is_barred(self);
    if (barred.c) {
        self = barred.x;
        step_back_fine(actor_y_part + self, actor_map_y + self, actor_speed_y_part + self, actor_speed_y + self);
    }
}
