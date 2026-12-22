/* A boss's two side parts, which copy its place and pictures, and the letting go of a caught character. */
#include "som.h"

enum { HERO_RECORDS = 0xE000 };

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    u16 swapped = (u16)(hero << 8 | hero >> 8);

    return (u16)((u16)(swapped << 1) + HERO_RECORDS);
}

/*
 * @routine C2:5329 EnemySideBossLetGo
 * WHAT IT DOES: Lets go of the character the boss had caught.
 * HOW: Unless the character's field $60 is in use or the boss itself is beaten (bit 15 of $190), animation
 * $0E goes to $1E5 of his record. In any case his $1B4 becomes 1, which ends the hold at once, and bit 7 of
 * $0E is taken off.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemySideBossLetGo(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    if (rd8(actor_effect + hero) == 0 && (rd8(actor_conditions + self) & 0x80) == 0) {
        wr8(actor_act_wanted + hero, 0x0E);
    }
    wr8(actor_held_time + hero, 1);
    clear8(actor_look_marks + hero, 0x80);
}

/*
 * @routine C2:5354 EnemySidePartUpdate
 * WHAT IT DOES: One frame of a side part, an actor of its own that belongs to a boss.
 * HOW: The state in the record ($94) picks the routine: 0 starts, 1 follows.
 * WAITS: no.
 * Entry: self, the part's record. Exit: true when the part is to go.
 */
bool EnemySidePartUpdate(u16 self)
{
    return EnemySidePartStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:5360 EnemySidePartStart
 * WHAT IT DOES: Start of a side part: puts it in play with its first picture and its movement.
 * HOW: Next state, animation $87 (kept in $B4 to notice a change), the movement routine in $90. The second
 * part ($B2 not 0) is turned over by bit 6 of $98. The first follow step comes in the same frame. The US
 * version first writes $C7 to $A2.
 * WAITS: no.
 * Entry: nothing. Exit: true when the part is to go.
 */
bool EnemySidePartStart(void)
{
    enum { FIRST_ANIMATION = 0x0087, TURNED_OVER = 0x0040 };
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    inc16(actor_state + self);
    wr16(actor_in_use + self, 1);
    wr16(actor_start_routine + self, FIRST_ANIMATION);
    ActorSetAnimation(FIRST_ANIMATION, self);
    wr16(actor_move_routine + self, at_EnemySidePartMove);
    if (rd16(actor_script_place + self) != 0) {
        set16(actor_look + self, TURNED_OVER);
    }
    return EnemySidePartFollow();
}

/*
 * @routine C2:538B EnemySidePartFollow
 * WHAT IT DOES: Keeps a side part's picture in step with its owner until the owner is beaten.
 * HOW: The owner's record is in $B0; from the owner's state 6 on the part goes.
 * WAITS: no.
 * Entry: nothing. Exit: true when the part is to go.
 */
bool EnemySidePartFollow(void)
{
    enum { OWNER_GONE = 6 };
    u16 self = rd16(actor_now);
    u16 owner = rd16(actor_owner + self);

    if (rd16(actor_state + owner) >= OWNER_GONE) {
        return true;
    }
    EnemySidePartPicture(self, owner);
    return false;
}

/*
 * @routine C2:539F EnemySidePartMove
 * WHAT IT DOES: Movement each frame: the part stands where its owner does.
 * HOW: 40 dots nearer to the front than the owner and 80 higher, so that it shows 40 dots above him.
 * WAITS: no.
 * Entry: self, the part's record. Exit: nothing.
 */
void EnemySidePartMove(u16 self)
{
    u16 owner = rd16(actor_owner + self);

    wr16(actor_map_y + self, (u16)(rd16(actor_map_y + owner) + 0x0028));
    wr16(actor_map_x + self, rd16(actor_map_x + owner));
    wr16(actor_altitude + self, (u16)(rd16(actor_altitude + owner) + 0x0050));
}

/*
 * @routine C2:53BD EnemySidePartPicture
 * WHAT IT DOES: Gives a side part the animation that goes with its owner's present picture.
 * HOW: The owner's $7A picks a word from a table; the first and the second part ($B2) have one each. A new
 * animation is started only if it is not the one in $B4.
 * WAITS: no.
 * Entry: self, the part's record; owner, the boss's. Exit: nothing.
 */
void EnemySidePartPicture(u16 self, u16 owner)
{
    u32 animations = rd16(actor_script_place + self) != 0 ? side_part_animations_second : side_part_animations_first;
    u16 picture = rd16(actor_step + owner);
    u16 animation = rd16(animations + (u16)(picture << 1));

    self = rd16(actor_now);
    if (animation != rd16(actor_start_routine + self)) {
        wr16(actor_start_routine + self, animation);
        ActorSetAnimation(animation, self);
    }
}
