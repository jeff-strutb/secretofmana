/* A thing that circles round a boss: its two angles and its place on the circle. */
#include "som.h"

enum { ANGLE_ACROSS_STEP = 0x002A, ANGLE_DOWN_STEP = 0x0020 };

/* The middle's place, the part's own offset, and a sine or cosine times the radius. */
static u16 place_on_circle(u32 wave, u32 offset, u32 middle)
{
    bool carry = false;
    u16 self, sum;

    wr16(multiply_a, rd16(actor_start_routine + rd16(actor_now)));
    wr16(multiply_b, rd16(wave));
    ActorMultiplySignedWords();
    sum = rd16(product_low + 1);
    self = rd16(actor_now);
    sum = add16(sum, rd16(offset + self), &carry);
    return add16(sum, rd16(middle), &carry);
}

/*
 * @routine C2:649D EnemyCirclerTurn
 * WHAT IT DOES: Turns the circling part on by one frame and works out where on its circle it is.
 * HOW: The angle for the way across ($B0) goes on by 42 of 1024, the one for the way down ($B2) by 32, so the
 * two drift apart and the circle keeps changing its shape. The sine of the first goes to $0295, the cosine of
 * the second to $0297.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyCirclerTurn(u16 self)
{
    u16 angle = (u16)(rd16(actor_owner + self) + ANGLE_ACROSS_STEP);

    wr16(actor_owner + self, angle);
    wr16(actor_scratch_1, ActorSine(angle).a);

    self = rd16(actor_now);
    angle = (u16)(rd16(actor_script_place + self) + ANGLE_DOWN_STEP);
    wr16(actor_script_place + self, angle);
    wr16(actor_scratch_2, ActorCosine(angle).a);
}

/*
 * @routine C2:64BE EnemyCirclerPlace
 * WHAT IT DOES: Puts the circling part at its place round the actor it belongs to.
 * HOW: $BA of the record names the actor in the middle, $B4 is the radius and $B6 and $B8 a fixed offset. The
 * sine at $0295 and the cosine at $0297 are each multiplied by the radius. The offset and the middle are
 * added in one chain, so a carry out of the first sum adds one dot.
 * WAITS: no.
 * Entry: self, the actor's record; the sines of EnemyCirclerTurn. Exit: nothing.
 */
void EnemyCirclerPlace(u16 self)
{
    u16 middle = rd16(actor_struck_choice + self);

    wr16(actor_scratch_3, rd16(actor_map_x + middle));
    wr16(actor_scratch_4, rd16(actor_map_y + middle));

    u16 place = place_on_circle(actor_scratch_1, actor_move_choice, actor_scratch_3);
    wr16(actor_map_x + rd16(actor_now), place);
    place = place_on_circle(actor_scratch_2, actor_attack_choice, actor_scratch_4);
    wr16(actor_map_y + rd16(actor_now), place);
}
