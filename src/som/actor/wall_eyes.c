/* The two eyes of the wall: they open, watch the characters with it, shut when hit and may come back. */
#include "som.h"

enum {
    WALL_GONE = 6,              /* the wall's last state */
    EYE_ASIDE = 0x0040,         /* how far an eye is from the wall's middle */
    EYE_BELOW = 0x0010,
    TURNED = 0x0040,
    DOWN = 0x8000
};

/* What both eyes begin with, in the picture and in the record. */
static void eye_show(u16 self)
{
    ActorSetAnimation(0x0000, self);
    wr16(actor_altitude + self, 0);
    inc16(actor_state + self);
    wr8(actor_height + 1 + self, 0);
    wr8(actor_colour_pace + self, 0);
    wr8(actor_object_height + self, 0);
    wr8(actor_facing + self, 1);
}

/* Makes the pupil that belongs to this eye, then loads the eye's own values by the wall's form. */
static void eye_make_pupil(u16 self, u16 update)
{
    struct r_x16_c pupil;
    u16 wall, form;

    wr16(actor_scratch_1, rd16(actor_owner + self));
    wr16(actor_scratch_2, rd16(actor_variant + self));
    pupil = ActorMake(update, 0x3901);
    wr16(actor_owner + pupil.x, rd16(actor_now));
    wr16(actor_script_place + pupil.x, rd16(actor_scratch_1));
    wr16(actor_variant + pupil.x, rd16(actor_scratch_2));

    self = rd16(actor_now);
    wall = rd16(actor_owner + self);
    form = rd16(actor_variant + wall);
    EnemyDoorLoadValues((u8)rd16(enemy_wall_eye_values + form), rd16(actor_now));
}

/* State 1 of both eyes: 60 frames after the start the eye opens. */
static bool eye_wait(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) >= 0x003C) {
        ActorSetAnimation(0x011A, self);
        inc16(actor_state + self);
        wr16(actor_frames + self, 0);
    }
    return false;
}

/* The place of an eye beside the wall. */
static void eye_place(u16 self, u16 wall, u16 aside)
{
    wr16(actor_map_x + self, (u16)(rd16(actor_map_x + wall) + aside));
    wr16(actor_map_y + self, (u16)(rd16(actor_map_y + wall) + EYE_BELOW));
}

/* State 2 of both eyes: open, beside the wall, looking where the wall looks, until it is hit. */
static bool eye_open(u16 aside)
{
    u16 self = rd16(actor_now);
    u16 wall = rd16(actor_owner + self);
    struct r_x16_c hit;

    if (rd16(actor_state + wall) == WALL_GONE) {
        return true;
    }
    hit = EnemyWallEyeHit(self);
    if (!hit.c) {
        self = hit.x;
        eye_place(self, wall, aside);
        wr16(actor_nearest_hero + self, rd16(actor_nearest_hero + wall));
        wr16(actor_hero_direction + self, rd16(actor_hero_direction + wall));
    }
    return false;
}

/* State 3 of both eyes: shut after a hit; after 24 frames it opens again or, beaten, is gone. */
static bool eye_shut(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_frames + self) < 0x0018) {
        return false;
    }
    if (rd16(actor_conditions + self) & DOWN) {
        inc16(actor_state + self);
        ActorSetAnimation(0x0000, self);
    } else {
        dec16(actor_state + self);
        ActorSetAnimation(0x0118, self);
    }
    wr16(actor_frames + self, 0);
    return false;
}

/* State 4 of both eyes: gone, until it is brought back. */
static bool eye_beaten(u16 aside)
{
    u16 self = rd16(actor_now);
    u16 wall = rd16(actor_owner + self);

    eye_place(self, wall, aside);
    if (rd16(actor_state + wall) == WALL_GONE) {
        return true;
    }
    if (!(rd16(actor_conditions + self) & DOWN)) {
        wr16(actor_state + self, 1);
    }
    return false;
}

/*
 * @routine C2:7EC3 EnemyWallLeftEyeUpdate
 * WHAT IT DOES: Runs the state of the wall's left eye.
 * HOW: The state number ($94) picks the routine: start, wait, open, shut, beaten.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the eye may go.
 */
bool EnemyWallLeftEyeUpdate(u16 self)
{
    return EnemyWallLeftEyeStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:7ED5 EnemyWallLeftEyeStart
 * WHAT IT DOES: State 0: brings the left eye into play, still empty, and makes its pupil.
 * HOW: Animation 0, height 0. The pupil keeps the eye's record in $B0, the wall's in $B2 and the wall's
 * form in $42. The form picks the number of the values the eye fights with ($6C or $7E). Then state 1 at
 * once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the eye stays.
 */
bool EnemyWallLeftEyeStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    wr16(actor_in_use + self, 1);
    wr16(actor_first_piece_look + self, 0x3000);
    eye_show(self);
    eye_make_pupil(self, at_EnemyWallLeftPupilUpdate);
    return EnemyWallLeftEyeWait();
}

/*
 * @routine C2:7F3C EnemyWallLeftEyeWait
 * WHAT IT DOES: State 1: waits 60 frames, then opens the eye.
 * HOW: Starts animation $11A and the frame count anew, and goes to state 2.
 * WAITS: no.
 * Entry: nothing. Exit: false, the eye stays.
 */
bool EnemyWallLeftEyeWait(void)
{
    return eye_wait();
}

/*
 * @routine C2:7F54 EnemyWallLeftEyeOpen
 * WHAT IT DOES: State 2: the left eye is open and keeps its place beside the wall.
 * HOW: $40 left of the wall's middle and $10 below it. Target and direction are copied from the wall. A
 * hit shuts the eye. With the wall in its last state the eye goes too.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallLeftEyeOpen(void)
{
    return eye_open((u16)-EYE_ASIDE);
}

/*
 * @routine C2:7F8A EnemyWallLeftEyeShut
 * WHAT IT DOES: State 3: the left eye is shut for 24 frames after a hit.
 * HOW: Then it opens again with animation $118 (state 2), or if it is beaten vanishes with animation 0
 * (state 4).
 * WAITS: no.
 * Entry: nothing. Exit: false, the eye stays.
 */
bool EnemyWallLeftEyeShut(void)
{
    return eye_shut();
}

/*
 * @routine C2:7FB5 EnemyWallLeftEyeBeaten
 * WHAT IT DOES: State 4: the left eye is beaten, but keeps its place, as the wall may bring it back.
 * HOW: When it is no longer beaten it goes back to state 1. With the wall in its last state the eye goes
 * too.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallLeftEyeBeaten(void)
{
    return eye_beaten((u16)-EYE_ASIDE);
}

/*
 * @routine C2:7FE5 EnemyWallEyeHit
 * WHAT IT DOES: Shuts an eye that has been hit.
 * HOW: Two routines take the record's hit marks; the answer of the first is not looked at. On a hit it goes
 * to the next state with animation $12E, starts the frame count anew and clears bit 7 of $0380.
 * WAITS: no.
 * Entry: self, the eye's record. Exit: the eye's record, and true if it was hit.
 */
struct r_x16_c EnemyWallEyeHit(u16 self)
{
    (void)ActorTakeSecondMark(self);
    if (!ActorWasStruck(self)) {
        return (struct r_x16_c){ self, false };
    }
    self = rd16(actor_now);
    inc16(actor_state + self);
    ActorSetAnimation(0x012E, self);
    wr16(actor_frames + self, 0);
    clear8(rules_flags, 0x80);
    return (struct r_x16_c){ self, true };
}

/*
 * @routine C2:8009 EnemyWallRightEyeUpdate
 * WHAT IT DOES: Runs the state of the wall's right eye.
 * HOW: The state number ($94) picks the routine: start, wait, open, shut, beaten.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the eye may go.
 */
bool EnemyWallRightEyeUpdate(u16 self)
{
    return EnemyWallRightEyeStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:801B EnemyWallRightEyeStart
 * WHAT IT DOES: State 0: brings the right eye into play, still empty, and makes its pupil.
 * HOW: As the left eye, but with the picture turned over (bit $40 of $98). Then state 1 at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the eye stays.
 */
bool EnemyWallRightEyeStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    wr16(actor_in_use + self, 1);
    wr16(actor_first_piece_look + self, 0x3000);
    set16(actor_look + self, TURNED);
    eye_show(self);
    eye_make_pupil(self, at_EnemyWallRightPupilUpdate);
    return EnemyWallRightEyeWait();
}

/*
 * @routine C2:808B EnemyWallRightEyeWait
 * WHAT IT DOES: State 1: waits 60 frames, then opens the eye.
 * HOW: Starts animation $11A and the frame count anew, and goes to state 2.
 * WAITS: no.
 * Entry: nothing. Exit: false, the eye stays.
 */
bool EnemyWallRightEyeWait(void)
{
    return eye_wait();
}

/*
 * @routine C2:80A3 EnemyWallRightEyeOpen
 * WHAT IT DOES: State 2: the right eye is open and keeps its place beside the wall.
 * HOW: $40 right of the wall's middle and $10 below it; the rest as the left eye.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallRightEyeOpen(void)
{
    return eye_open(EYE_ASIDE);
}

/*
 * @routine C2:80D9 EnemyWallRightEyeShut
 * WHAT IT DOES: State 3: the right eye is shut for 24 frames after a hit.
 * HOW: Then it opens again (state 2), or if it is beaten vanishes (state 4).
 * WAITS: no.
 * Entry: nothing. Exit: false, the eye stays.
 */
bool EnemyWallRightEyeShut(void)
{
    return eye_shut();
}

/*
 * @routine C2:8106 EnemyWallRightEyeBeaten
 * WHAT IT DOES: State 4: the right eye is beaten, but keeps its place, as the wall may bring it back.
 * HOW: When it is no longer beaten it goes back to state 1. With the wall in its last state the eye goes too.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallRightEyeBeaten(void)
{
    return eye_beaten(EYE_ASIDE);
}
