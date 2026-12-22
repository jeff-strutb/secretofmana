/* The actor that keeps a boss's picture on the turning layer: its size and its slow roll. */
#include "som.h"

enum { BOSS_GONE = 6 };         /* the boss's last state */

/* One of the turning layer's four numbers: `factor` times the size at $0295, without the low byte. */
static void scale(u32 to, u16 factor)
{
    wr16(multiply_a, factor);
    wr16(multiply_b, rd16(actor_scratch_1));
    ActorMultiplySignedWords();
    wr16(to, rd16(product_low + 1));
}

/*
 * @routine C2:8883 EnemyZoomFollowerUpdate
 * WHAT IT DOES: Runs the state of the actor that draws the boss on the turning layer.
 * HOW: The state number ($94) picks the routine: start, follow, end.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the actor may go.
 */
bool EnemyZoomFollowerUpdate(u16 self)
{
    return EnemyZoomFollowerStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:8891 EnemyZoomFollowerStart
 * WHAT IT DOES: State 0: brings the actor into play and sets the turning layer up.
 * HOW: Animation $10F, the shake and the angle at 0, the size number at its goal at once. The two numbers
 * at $02D5 and $02D7 are set to 48 and 32, twice over. Outside its picture the layer is empty ($C0 to
 * M7SEL). Then state 1 at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyZoomFollowerStart(void)
{
    u16 self = rd16(actor_now);
    int i;

    wr16(actor_in_use + self, 1);
    inc16(actor_state + self);
    ActorSetAnimation(0x010F, self);
    wr16(actor_owner + self, 0);
    wr16(actor_script_place + self, 0);
    wr16(actor_start_routine + self, rd16(actor_attack_choice + self));
    for (i = 0; i < 2; i++) {
        wr16(turn_centre_x, 0x0030);
        wr16(turn_centre_y, 0x0020);
    }
    wr8(M7SEL, 0xC0);
    return EnemyZoomFollowerFollow();
}

/*
 * @routine C2:88D0 EnemyZoomFollowerFollow
 * WHAT IT DOES: State 1: keeps the picture on the boss, brings its size to the goal and makes it throb.
 * HOW: The place is the boss's, 16 higher. The size number ($B4) goes one step to its goal; a sine divided
 * by 30 is added to it, while the boss is hit ($B2 of the boss) four times as fast and divided by 15. The
 * sine and cosine of the angle in $B2, which stays 0, times that size make the four numbers of the turning
 * layer at $02CD to $02D3. With the boss in its last state animation $17B starts and state 2 follows.
 * WAITS: no.
 * Entry: nothing. Exit: false, the actor stays.
 */
bool EnemyZoomFollowerFollow(void)
{
    u16 self = rd16(actor_now);
    u16 boss = rd16(actor_move_choice + self);
    u16 divisor, size;

    wr16(actor_map_x + self, rd16(actor_map_x + boss));
    wr16(actor_map_y + self, (u16)(rd16(actor_map_y + boss) - 0x0010));
    EnemyZoomStep(self);

    self = rd16(actor_now);
    wr16(multiply_a, ActorSine(rd16(actor_owner + self)).a);
    self = rd16(actor_now);
    boss = rd16(actor_move_choice + self);
    if (rd16(actor_script_place + boss) == 0) {
        wr16(actor_owner + self, (u16)(rd16(actor_owner + self) + 0x0040));
        divisor = 30;
    } else {
        wr16(actor_owner + self, (u16)(rd16(actor_owner + self) + 0x0100));
        divisor = 15;
    }
    wr16(multiply_b, divisor);
    ActorDivideSignedWords();
    self = rd16(actor_now);
    size = rd16(product_low);
    size = (u16)(size + rd16(actor_start_routine + self));
    wr16(actor_scratch_1, size);

    self = rd16(actor_now);
    wr16(actor_scratch_2, ActorSine(rd16(actor_script_place + self)).a);
    self = rd16(actor_now);
    wr16(actor_scratch_3, ActorCosine(rd16(actor_script_place + self)).a);

    scale(actor_scratch_4, rd16(actor_scratch_3));
    scale(actor_scratch_5, rd16(actor_scratch_2));
    u16 sine = rd16(actor_scratch_2);
    scale(actor_scratch_6, (u16)((sine ^ rd16(word_ones)) + 1));

    wr16(turn_matrix_a, rd16(actor_scratch_4));
    wr16(turn_matrix_b, rd16(actor_scratch_5));
    wr16(turn_matrix_c, rd16(actor_scratch_6));
    wr16(turn_matrix_d, rd16(actor_scratch_4));

    self = rd16(actor_now);
    boss = rd16(actor_move_choice + self);
    if (rd16(actor_state + boss) == BOSS_GONE) {
        inc16(actor_state + self);
        ActorSetAnimation(0x017B, self);
    }
    return false;
}
