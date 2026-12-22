/* The two pictures that go with the wall's eyes and change as the eyes do. */
#include "som.h"

enum { WALL_GONE = 6 };         /* the wall's last state */

/* What both pictures begin with. */
static void lid_start(u16 self, u16 animation)
{
#if !JP
    ActorSetPictureC7(self);
#endif
    wr16(actor_in_use + self, 1);
    ActorSetAnimation(animation, self);
    wr16(actor_altitude + self, 0);
    wr16(actor_screen_y + self, 0x07FF);
    inc16(actor_state + self);
}

/* Looks for the eye's picture ($A0) in a list of three and starts the animation that goes with it. */
static void lid_follow(u16 self, u32 pictures, u32 animations)
{
    u16 eye = rd16(actor_owner + self);
    u16 entry;

    wr16(actor_scratch_1, rd16(actor_picture + eye));
    for (entry = 0; entry != 6; entry += 2) {
        u16 picture = rd16(pictures + entry);

        if (picture == rd16(actor_scratch_1)) {
            u16 animation = rd16(animations + entry);

            ActorSetAnimation(animation, rd16(actor_now));
            return;
        }
    }
}

/*
 * @routine C2:8374 EnemyWallLeftLidUpdate
 * WHAT IT DOES: Runs the state of the picture that goes with the left eye.
 * HOW: The state number ($94) picks the routine: start or follow.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the picture may go.
 */
bool EnemyWallLeftLidUpdate(u16 self)
{
    return EnemyWallLeftLidStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:8380 EnemyWallLeftLidStart
 * WHAT IT DOES: State 0: brings the picture into play.
 * HOW: Animation $12C, height 0, $22 at $07FF; then state 1 at once.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallLeftLidStart(void)
{
    lid_start(rd16(actor_now), 0x012C);
    return EnemyWallLeftLidFollow();
}

/*
 * @routine C2:839D EnemyWallLeftLidFollow
 * WHAT IT DOES: State 1: changes with the left eye until the wall is gone.
 * HOW: The wall's record is in $B2, the eye's in $B0.
 * WAITS: no.
 * Entry: nothing. Exit: true when the wall is gone.
 */
bool EnemyWallLeftLidFollow(void)
{
    u16 self = rd16(actor_now);
    u16 wall = rd16(actor_script_place + self);

    if (rd16(actor_state + wall) == WALL_GONE) {
        return true;
    }
    EnemyWallLeftLidPicture(self);
    return false;
}

/*
 * @routine C2:83B1 EnemyWallLeftLidPicture
 * WHAT IT DOES: Starts the animation that goes with the left eye's picture.
 * HOW: The picture's address is looked for in a list of three; the animation ($12C, $12B or $12A) stands at
 * the same place of a second list. Any other picture changes nothing.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyWallLeftLidPicture(u16 self)
{
    lid_follow(self, enemy_wall_left_pictures, enemy_wall_left_animations);
}

/*
 * @routine C2:83D8 EnemyWallRightLidUpdate
 * WHAT IT DOES: Runs the state of the picture that goes with the right eye.
 * HOW: The state number ($94) picks the routine: start, follow, gone.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the picture may go.
 */
bool EnemyWallRightLidUpdate(u16 self)
{
    return EnemyWallRightLidStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:83E6 EnemyWallRightLidStart
 * WHAT IT DOES: State 0: brings the picture into play.
 * HOW: Animation $132, height 0, $22 at $07FF; then state 1 at once.
 * WAITS: no.
 * Entry: nothing. Exit: false, the picture stays.
 */
bool EnemyWallRightLidStart(void)
{
    lid_start(rd16(actor_now), 0x0132);
    return EnemyWallRightLidFollow();
}

/*
 * @routine C2:8403 EnemyWallRightLidFollow
 * WHAT IT DOES: State 1: stays on the wall and changes with the right eye until the wall is gone.
 * HOW: The place is the wall's own. With the wall in its last state animation $133 starts and state 2
 * follows.
 * WAITS: no.
 * Entry: nothing. Exit: false, the picture stays.
 */
bool EnemyWallRightLidFollow(void)
{
    u16 self = rd16(actor_now);
    u16 wall = rd16(actor_script_place + self);

    if (rd16(actor_state + wall) == WALL_GONE) {
        ActorSetAnimation(0x0133, self);
        inc16(actor_state + self);
        return false;
    }
    wr16(actor_map_x + self, rd16(actor_map_x + wall));
    wr16(actor_map_y + self, rd16(actor_map_y + wall));
    EnemyWallRightLidPicture(self);
    return false;
}

/*
 * @routine C2:842C EnemyWallRightLidEnd
 * WHAT IT DOES: State 2: the picture is finished.
 * HOW: Hands back carry set, which takes the actor away.
 * WAITS: no.
 * Entry: nothing. Exit: true, the actor is done.
 */
bool EnemyWallRightLidEnd(void)
{
    return true;
}

/*
 * @routine C2:842E EnemyWallRightLidPicture
 * WHAT IT DOES: Starts the animation that goes with the right eye's picture.
 * HOW: As for the left eye, with lists of its own; the animations are $132, $131 and $130.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyWallRightLidPicture(u16 self)
{
    lid_follow(self, enemy_wall_right_pictures, enemy_wall_right_animations);
}
