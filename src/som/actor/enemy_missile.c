/* A thing a boss sends out: it opens, flies up, comes down on a character and bursts. */
#include "som.h"

/*
 * @routine C2:89D1 EnemyMissileUpdate
 * WHAT IT DOES: Runs the missile's state for this frame.
 * HOW: The state number ($94) picks the routine: start, open, fly, burst.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the missile is done and may go.
 */
bool EnemyMissileUpdate(u16 self)
{
    return EnemyMissileStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:89E1 EnemyMissileStart
 * WHAT IT DOES: State 0: brings the missile into play with its opening animation.
 * HOW: Marks the record as in use, goes to the next state, starts animation $10C and runs that state at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the missile stays.
 */
bool EnemyMissileStart(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_in_use + self, 1);
    inc16(actor_state + self);
    ActorSetAnimation(0x010C, self);
    return EnemyMissileOpen();
}

/*
 * @routine C2:89F2 EnemyMissileOpen
 * WHAT IT DOES: State 1: waits for the opening animation to end, then lets the missile fly.
 * HOW: Once the animation is over it starts animation $10D, sets the height to 16, the speed upwards $C6
 * and $B4, which holds that of the frame before, to 30, and the movement routine that adds the speed to the
 * place.
 * WAITS: no.
 * Entry: nothing. Exit: false, the missile stays.
 */
bool EnemyMissileOpen(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) == 0) {
        inc16(actor_state + self);
        ActorSetAnimation(0x010D, self);
        wr16(actor_altitude + self, 0x0010);
        wr16(actor_rise + self, 0x001E);
        wr16(actor_start_routine + self, 0x001E);
        wr16(actor_move_routine + self, at_ActorMoveFree);
    }
    return false;
}

/*
 * @routine C2:8A19 EnemyMissileFly
 * WHAT IT DOES: State 2: the missile flies up, turns over a character and comes down on him, then bursts.
 * HOW: In the frame its speed upwards $C6 turns negative, when that of the frame before, $B4, is not yet, it
 * is put on the place of the character whose record $B2 holds. $C6 is then copied to $B4. At height 0
 * animation $10E starts and height, movement and $B4 are cleared.
 * WAITS: no.
 * Entry: nothing. Exit: false, the missile stays.
 */
bool EnemyMissileFly(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_rise + self) & 0x8000) {
        if (!(rd16(actor_start_routine + self) & 0x8000)) {
            u16 target = rd16(actor_script_place + self);

            wr16(actor_map_x + self, rd16(hero_x + target));
            wr16(actor_map_y + self, rd16(hero_y + target));
        }
    }
    wr16(actor_start_routine + self, rd16(actor_rise + self));
    if (rd16(actor_altitude + self) == 0) {
        inc16(actor_state + self);
        ActorSetAnimation(0x010E, self);
        wr16(actor_altitude + self, 0);
        wr16(actor_move_routine + self, 0);
        wr16(actor_start_routine + self, 0);
    }
    return false;
}

/*
 * @routine C2:8A53 EnemyMissileBurst
 * WHAT IT DOES: State 3: the burst, which touches the characters once and ends with its animation.
 * HOW: As long as $B4 is 0 the touch is tried; when it takes, $B4 becomes $FFFF and it is not tried again.
 * WAITS: no.
 * Entry: nothing. Exit: true when the animation is over.
 */
bool EnemyMissileBurst(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_start_routine + self) == 0) {
        struct r_x16_c touch = ActorMissileIsOver(self);

        if (touch.c) {
            self = rd16(actor_now);
            wr16(actor_start_routine + self, rd16(word_ones));
        }
    }
    self = rd16(actor_now);
    return rd16(actor_animation_runs + self) == 0;
}
