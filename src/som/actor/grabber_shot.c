/* What the lifting boss sends out: a short picture at its place, and a shot that follows a character. */
#include "som.h"

enum { HERO_RECORDS = 0xE000 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/*
 * @routine C2:6C9F EnemyGrabberPuffUpdate
 * WHAT IT DOES: Runs the state of the short picture at the boss's place.
 * HOW: The state number ($94) picks one of two routines: start, wait.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the picture may go.
 */
bool EnemyGrabberPuffUpdate(u16 self)
{
    return EnemyGrabberPuffStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:6CAB EnemyGrabberPuffStart
 * WHAT IT DOES: State 0 of the short picture: brings it into play.
 * HOW: Animation $D9, drawing place $07FF, which is in front of everything, then the next state at once.
 * WAITS: no.
 * Entry: nothing. Exit: true when the picture may go.
 */
bool EnemyGrabberPuffStart(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_state + self);
    ActorSetAnimation(0x00D9, self);
    wr16(actor_in_use + self, 1);
    wr16(actor_screen_y + self, 0x07FF);
    return EnemyGrabberPuffWait();
}

/*
 * @routine C2:6CC2 EnemyGrabberPuffWait
 * WHAT IT DOES: State 1 of the short picture: lets it stand for 38 frames.
 * HOW: Compares the actor's count of frames.
 * WAITS: no.
 * Entry: nothing. Exit: true when the time is over.
 */
bool EnemyGrabberPuffWait(void)
{
    u16 self = rd16(actor_now);

    return rd16(actor_frames + self) >= 0x0026;
}

/*
 * @routine C2:6D6F EnemyGrabberShotUpdate
 * WHAT IT DOES: Runs the state of the shot.
 * HOW: The state number ($94) picks one of two routines: start, fly.
 * WAITS: no.
 * Entry: nothing. Exit: true when the shot may go.
 */
bool EnemyGrabberShotUpdate(void)
{
    u16 self = rd16(actor_now);

    return EnemyGrabberShotStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:6D7D EnemyGrabberShotStart
 * WHAT IT DOES: State 0 of the shot: brings it into play.
 * HOW: Animation $E5 on the ground, on the same layer of the map as the character ($0B), with the common
 * movement by speed, then the next state's work at once.
 * WAITS: no.
 * Entry: nothing. Exit: true when the shot may go.
 */
bool EnemyGrabberShotStart(void)
{
    u16 self = rd16(actor_now);
    u16 hero;

    inc16(actor_state + self);
    ActorSetAnimation(0x00E5, self);
    wr16(actor_script_place + self, 0);
    wr16(actor_altitude + self, 0);
    wr16(actor_in_use + self, 1);
    hero = hero_record(rd16(actor_nearest_hero + self));
    wr8(actor_plane + self, rd8(actor_plane + hero));
    wr16(actor_move_routine + self, at_ActorMoveFree);
    return EnemyGrabberShotFly();
}

/*
 * @routine C2:6DAE EnemyGrabberShotFly
 * WHAT IT DOES: State 1 of the shot: steers it towards the character until it hits.
 * HOW: His direction picks a change of speed from the table at DC:E440, with no speed above 2. A counter in
 * $B2 looks meant to do this only every third frame, but the test is the wrong way round: the count is put
 * back to 0 each time and the shot is steered in every frame. The place down is also its drawing place.
 * WAITS: no.
 * Entry: nothing. Exit: true when the shot may go.
 */
bool EnemyGrabberShotFly(void)
{
    enum { STEER_EVERY = 3, TOP_SPEED = 2 };
    u16 self = rd16(actor_now);
    u16 direction;

    inc16(actor_script_place + self);
    if (rd16(actor_script_place + self) < STEER_EVERY) {
        wr16(actor_script_place + self, 0);
        direction = ActorHeroDirection8((u8)rd16(actor_nearest_hero + self)).a;
        self = rd16(actor_now);
        wr16(actor_hero_direction + self, direction);
        wr16(setup_progress, TOP_SPEED);
        wr16(actor_scratch_pointer + 1, 0xDC00);
        wr16(actor_scratch_pointer, 0xE440);
        ActorSpeedUpTowards(self);
    }
    wr16(actor_screen_y + self, rd16(actor_map_y + self));
    return ActorMissileIsOver(self).c;
}
