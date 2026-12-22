/* The shot of the boss that shoots along a row: it steers itself towards a character and bursts on him. */
#include "som.h"

/*
 * @routine C2:7456 EnemyMarksmanShotUpdate
 * WHAT IT DOES: Runs the state of the shot.
 * HOW: The state number ($94) picks one of three routines: start, fly, burst.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the shot may go.
 */
bool EnemyMarksmanShotUpdate(u16 self)
{
    return EnemyMarksmanShotStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:7464 EnemyMarksmanShotStart
 * WHAT IT DOES: State 0 of the shot: brings it into play.
 * HOW: Animation $104 and the common movement by speed.
 * WAITS: no.
 * Entry: nothing. Exit: false, the shot stays.
 */
bool EnemyMarksmanShotStart(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_state + self);
    ActorSetAnimation(0x0104, self);
    wr16(actor_script_place + self, 0);
    wr16(actor_in_use + self, 1);
    wr16(actor_move_routine + self, at_ActorMoveFree);
    return false;
}

/*
 * @routine C2:7480 EnemyMarksmanShotFly
 * WHAT IT DOES: State 1 of the shot: steers it towards its character and turns its picture the way it flies.
 * HOW: The character's direction picks a change of speed from the table at DC:E545, with no speed above 4.
 * The direction of the speed itself then picks one of eight animations and the two bits that mirror it. On a
 * hit it gets the burst, animation $15C, with colour run $27. The hit is also reported when the boss is gone;
 * then the record handed back is the boss's, and the burst is started there and not on the shot.
 * WAITS: no.
 * Entry: nothing. Exit: false, the shot stays.
 */
bool EnemyMarksmanShotFly(void)
{
    enum { TOP_SPEED = 4 };
    u16 self = rd16(actor_now);
    u16 direction = ActorHeroDirection8((u8)rd16(actor_nearest_hero + self)).a;
    u16 entry, look;

    self = rd16(actor_now);
    wr16(actor_hero_direction + self, direction);
    wr16(setup_progress, TOP_SPEED);
    wr16(actor_scratch_pointer + 1, 0xDC00);
    wr16(actor_scratch_pointer, 0xE545);
    ActorSpeedUpTowards(self);

    wr16(multiply_a, rd16(actor_speed_x + self));
    wr16(multiply_b, rd16(actor_speed_y + self));
    wr16(product_low, 0);
    wr16(remainder, 0);
    entry = (u16)(ActorDirectionOf8() << 1);
    wr16(actor_scratch_2, rd16(marksman_shot_mirrors + entry));
    look = rd16(marksman_shot_animations + entry);
    self = rd16(actor_now);
    ActorSetAnimation(look, self);
    look = (u16)(rd16(actor_look + self) & 0xFF3F);
    look |= rd16(actor_scratch_2);
    wr16(actor_look + self, look);
    wr16(actor_screen_y + self, rd16(actor_map_y + self));

    struct r_x16_c hit = ActorMissileIsOver(self);
    if (hit.c) {
        ActorSetAnimation(0x015C, hit.x);
        (void)ActorUnpackToRam(0x0027);
        self = rd16(actor_now);
        inc16(actor_state + self);
        wr16(actor_move_routine + self, 0);
    }
    return false;
}

/*
 * @routine C2:74EE EnemyMarksmanShotBurst
 * WHAT IT DOES: State 2 of the shot: waits for the end of the burst.
 * HOW: $9E of the record is 0 once the animation is over.
 * WAITS: no.
 * Entry: nothing. Exit: true when the shot may go.
 */
bool EnemyMarksmanShotBurst(void)
{
    u16 self = rd16(actor_now);

    return rd16(actor_animation_runs + self) == 0;
}
