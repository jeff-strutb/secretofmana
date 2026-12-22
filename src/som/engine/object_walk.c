/* Walking: the objects that are no heroes, and what the ground and a push do to anyone's speed. */
#include "som.h"

enum { RECORD = 0x0200, FIRST_OBJECT = 0x0600, FIGHTS_HERE = 0x80 };
/* A speed is a size in seven bits, with bit 7 for left or up. */
enum { SIZE = 0x7F, BACKWARDS = 0x80 };

/* Makes a speed that is not 0 the slowest there is. */
static void slow_down(u32 speed_at)
{
    u8 speed = rd8(speed_at);
    if (speed != 0) {
        wr8(speed_at, (speed & BACKWARDS) | 1);
    }
}

/* Holds a speed down to a limit. The place is shifted before the new speed goes there. */
static void hold_down(u32 speed_at, u8 limit)
{
    u8 size = (u8)(rd8(speed_at) << 1);
    if (size < (limit + 1) * 2) {
        return;
    }
    u8 speed = rd8(speed_at);
    wr8(speed_at, (u8)(speed << 1));
    wr8(speed_at, (speed & BACKWARDS) | limit);
}

/* Turns a size with a sign into a number below 0 and back; the sum is the same both ways. */
static u8 other_form(u8 speed)
{
    return (u8)((speed ^ SIZE) + 1);
}

/* Adds what the ground carries along, whose size is in $00. */
static void carry_along(u32 speed_at, bool backwards)
{
    u8 speed = rd8(speed_at);
    if (speed & BACKWARDS) {
        speed = other_form(speed);
    }
    u8 by = rd8(scratch_a);
    speed = (u8)(backwards ? speed - by : speed + by);
    if (speed & 0x80) {
        speed = other_form(speed) | BACKWARDS;
    }
    wr8(speed_at, speed);
}

/* Turns a hero to where his speed takes him; across goes before down. */
static void face_by_speed(u16 x)
{
    enum { UP = 0, DOWN = 1, RIGHT = 2, LEFT = 0x82 };

    u8 speed = rd8(object_speed_x + x);
    if (speed != 0) {
        wr8(object_facing + x, speed & BACKWARDS ? LEFT : RIGHT);
        return;
    }
    speed = rd8(object_speed_y + x);
    if (speed != 0) {
        wr8(object_facing + x, speed & BACKWARDS ? UP : DOWN);
    }
}

/*
 * @routine C0:D1FE ObjectWalkOthers
 * WHAT IT DOES: Moves all objects that are no heroes by their speeds.
 * HOW: Nothing while a boss is in play (bit 7 of $5C). Their records of 512 bytes
 * begin at $E600; there are three on a map with fights (bit 7 of $ED), else nine.
 * WAITS: no.
 * Entry: a is not used. Exit: nothing.
 */
void ObjectWalkOthers(u8 a)
{
    enum { ENEMIES_END = 0x0C00, OBJECTS_END = 0x1800 };

    (void)a;
    if (rd8(boss_flags) & 0x80) {
        return;
    }
    u16 who = FIRST_OBJECT;
    u16 end;
    do {
        ObjectWalkOther(who);
        who += RECORD;
        end = rd8(map_has_fights) & FIGHTS_HERE ? ENEMIES_END : OBJECTS_END;
    } while (who < end);
}

/*
 * @routine C0:D229 ObjectWalkOther
 * WHAT IT DOES: Moves an object that is no hero by its speed.
 * HOW: Nothing for one that is absent or out of play. With a pace at $36 it moves
 * only when the count at $37 runs out. The speed upward at $08 changes its height
 * unless bit 7 of $60 is set. Speeds, place, plane and the camera of its layer
 * are laid out from $12 to $1F, with how far it reaches, from the size of its
 * shadow, in $1A. The step is tried against the map, except for an enemy without
 * bit 7 at $74, which just goes. The tile's low three bits, unless bit 2 of
 * its first byte is set, give the object's priority in the picture.
 * WAITS: no.
 * Entry: x the record's offset. Exit: nothing.
 */
void ObjectWalkOther(u16 x)
{
    wr16(work_a, x);
    u8 state = rd8(object_state + x);
    if (state == 0 || (state & 0x80)) {
        return;
    }
    u8 pace = rd8(object_pace + x);
    if (pace != 0) {
        if (!(dec8(object_pace_count + x) & 0x80)) {
            return;
        }
        wr8(object_pace_count + x, pace);
    }
    if (!(rd8(object_effect + x) & 0x80)) {
        u8 rise = rd8(object_rise + x);
        if (rise != 0) {
            ObjectRise(rise, x, (rise & 0x80) != 0);
        }
    }

    wr8(work_o, rd8(object_speed_x + x));
    wr8(work_p, rd8(object_speed_y + x));
    wr16(work_g, rd16(map_scroll_x));
    wr16(work_i, rd16(map_scroll_y));
    u8 shadow = rd8(object_shadow_size + x) & 0x03;
    wr8(work_k, (u8)((shadow + 1) * 4 + 6));
    u8 plane = rd8(object_plane + x);
    wr8(work_l, plane);
    if (plane & 0x80) {
        wr16(work_g, rd16(map_second_scroll_x));
        wr16(work_i, rd16(map_second_scroll_y));
    }
    wr16(work_c, rd16(object_x + x));
    wr16(object_now, rd16(object_y + x));
    ObjectWalkOnGround();

    u8 steps = rd8(work_p);
    steps |= rd8(work_o);
    if (steps == 0) {
        return;
    }
    u16 who = rd16(work_a);
    if (!(rd8(map_has_fights) & FIGHTS_HERE) || (rd8(object_height + who) & 0x80)) {
        if (ObjectWalkTryGround()) {
            return;
        }
        who = rd16(work_a);
        if (!(rd8(scratch_a) & 0x04)) {
            u8 priority = rd8(scratch_b) & 0x07;
            if (priority != 0) {
                wr8(object_priority + who, priority);
            }
        }
    }
    ObjectWalkTakeStep(who);
}

/*
 * @routine C0:D2C2 ObjectRise
 * WHAT IT DOES: Changes an object's height by its speed upward.
 * HOW: The height stays from 0 to $7F; at either end the speed becomes 0.
 * WAITS: no.
 * Entry: a the speed, x the record's offset, n set when it goes down. Exit: nothing.
 */
void ObjectRise(u8 a, u16 x, bool n)
{
    enum { GROUND = 0, HIGHEST = 0x7F };

    u8 height = (u8)(a + rd8(object_lift + x));
    if (height & 0x80) {
        wr8(object_rise + x, 0);
        height = n ? GROUND : HIGHEST;
    }
    wr8(object_lift + x, height);
}

/* The speed after meeting another object: stopped or pushed, across and down. */
static void heed_meeting(u16 x)
{
    enum { STOPPED_ACROSS = 0x01, STOPPED_DOWN = 0x02, PUSHED_ACROSS = 0x04, PUSHED_DOWN = 0x08 };
    enum { STAYS = 0x80 };

    u8 met = rd8(object_met_flags + x);
    if (met == 0) {
        return;
    }
    if (met & STOPPED_ACROSS) {
        met &= STAYS | PUSHED_DOWN | STOPPED_DOWN;
        wr8(work_o, 0);
    }
    if (met & STOPPED_DOWN) {
        met &= STAYS | PUSHED_ACROSS | STOPPED_ACROSS;
        wr8(work_p, 0);
    }
    if (met & PUSHED_ACROSS) {
        wr8(work_o, rd8(object_pushed_x + x));
    }
    if (met & PUSHED_DOWN) {
        wr8(work_p, rd8(object_pushed_y + x));
    }
    wr8(object_met_flags + x, met & STAYS);
}

/* Whether the ground does nothing to this object just now. */
static bool ground_is_idle(u16 x)
{
    if (rd8(object_effect + x) != 0) {
        return true;
    }
    if (rd8(object_deed + x) != 0) {
        return true;
    }
    return (rd8(hold_marks) & 0x80) != 0;
}

/* Stairs: slanting steps, or a pause between steps. */
static void walk_on_stairs(u16 x)
{
    enum { DOWN_TO_RIGHT = 0x01, GO_ACROSS = 0x02, STEP_TIME = 0x04, SOUND = 0xEF };

    if (rd8(frame_counter) & STEP_TIME) {
        if (!(rd8(scratch_a) & GO_ACROSS)) {
            return;
        }
        if (rd8(frame_counter) & 1) {
            return;
        }
        u8 kind = rd8(scratch_a);
        wr8(scratch_a, kind >> 1);
        u8 across = rd8(work_o);
        if (across != 0) {
            wr8(work_p, kind & DOWN_TO_RIGHT ? across : across ^ BACKWARDS);
        }
        return;
    }

    u8 speed = rd8(rd8(scratch_a) & GO_ACROSS ? work_o : work_p);
    if (speed == 0) {
        return;
    }
    wr8(work_o, 0);
    wr8(work_p, 0);
    if (rd8(object_sound) & 0x80) {
        return;
    }
    if (rd8(object_player + x) == 0) {
        return;
    }
    if (rd8(frame_counter) & 0x07) {
        return;
    }
    ObjectAskSoundAtPlace(SOUND, x);
}

/* Something pushed onto its place on the ground: it stays there and the tile's event begins. */
static void start_tile_event(u16 x)
{
    u8 busy = rd8(object_deed + x);
    busy |= rd8(object_lift + x);
    if (busy != 0) {
        return;
    }
    wr16(led_hero, rd16(object_pusher + x));
    wr16(event_object, x);
    wr16(work_o, 0);
    wr16(object_speed_x + x, 0);
    u16 tile = rd16(object_ground + x);
    wr16(object_ground + x, 0);
    wr16(scratch_a, tile & 0x000F);
    u16 event = (tile >> 4 & 0x0FF0) | rd16(scratch_a);
    /* y and the overflow flag still hold these; the call only hands them on */
    u16 camera_y = rd16(work_i);
    bool overflow = (rd8(object_body_traits + x) & 0x40) != 0;
    (void)EventStartFar(event, camera_y, overflow);
}

/*
 * @routine C0:D2E0 ObjectWalkOnGround
 * WHAT IT DOES: Changes a step by what the object has run into and by the ground it
 * stands on, and sets a hero's animation.
 * HOW: Another object may have stopped or pushed it ($29 of the record). One whose
 * recharging or charging at $1A and $1B goes on creeps at speed 1. Then
 * the high digit of the tile's byte at $48 says what the ground does. 2, stairs:
 * for four frames of eight an object stands, a led hero with a sound, and in the
 * others, where the stairs go across, it goes up or down by every second step
 * across. 3, the ground carries it along: bits 0 and 1 the direction (up, down,
 * left, right), bits 2 and 3 the speed less 1; the animation is chosen before
 * that. 4, a sound with the low digit in its number. $D, for an object with bit 7
 * at $71 while no event runs: it stops there and the event whose number is
 * in the tile begins, with the hero who pushed it as the led one. During an event
 * the led hero and the event's own object are left alone.
 * WAITS: no.
 * Entry: the step laid out from $10 to $1F. Exit: the step in $1E and $1F.
 */
void ObjectWalkOnGround(void)
{
    enum { KIND = 0xF0, STAIRS = 0x20, CARRIES = 0x30, SOUNDS = 0x40, HAS_EVENT = 0xD0 };
    enum { CARRIED_UP = 0, CARRIED_DOWN = 1, CARRIED_LEFT = 2 };

    u16 x = rd16(work_a);
    heed_meeting(x);
    if (ground_is_idle(x)) {
        ObjectWalkAnimation();
        return;
    }

    bool acts_in_event = false;
    if (rd8(event_state) != 0) {
        if (x >= FIRST_OBJECT) {
            if (x == rd16(event_object)) {
                ObjectWalkAnimation();
                return;
            }
            acts_in_event = true;
        } else if (x == rd16(led_hero)) {
            ObjectWalkAnimation();
            return;
        }
    }
    if (!acts_in_event) {
        if (rd8(hero_charge_level + x) != 0 || rd8(hero_charge_step + x) >= 2) {
            slow_down(work_o);
            slow_down(work_p);
        }
    }

    u8 ground = rd8(object_ground + x);
    wr8(scratch_a, ground);
    switch (ground & KIND) {
    case HAS_EVENT:
        if ((rd8(object_body_traits + x) & 0x80) && rd8(event_state) == 0) {
            start_tile_event(x);
            return;
        }
        break;
    case STAIRS:
        walk_on_stairs(x);
        break;
    case CARRIES: {
        u8 how = rd8(scratch_a);
        ObjectWalkAnimation();
        wr8(scratch_a, (u8)((how >> 2 & 0x03) + 1));
        u8 way = how & 0x03;
        carry_along(way <= CARRIED_DOWN ? work_p : work_o, way == CARRIED_UP || way == CARRIED_LEFT);
        return;
    }
    case SOUNDS: {
        u8 sound = (rd8(scratch_a) & 0x0F) | 0x70;
        if (sound != rd8(object_sound)) {
            ObjectAskSoundFar(sound | 0x80, x);
        }
        break;
    }
    default:
        break;
    }
    ObjectWalkAnimation();
}

/*
 * @routine C0:D47A ObjectForgetMeeting
 * WHAT IT DOES: Forgets that the object has met another.
 * HOW: Clears $29 of the record.
 * WAITS: no.
 * Entry: x the record's offset. Exit: nothing.
 */
void ObjectForgetMeeting(u16 x)
{
    wr8(object_met_flags + x, 0);
}

/* The animation of a hero whom nothing ails. */
static u8 usual_animation(u16 x)
{
    enum { STANDS = 0, WALKS = 1, RUNS = 2, STANDS_ARMED = 3, CREEPS = 4, PUSHES = 8, RUNS_FROM = 3 };

    u8 speed = rd8(work_o);
    if (speed == 0) {
        speed = rd8(work_p);
    }
    if (rd8(object_met_flags + x) & 0x80) {
        wr8(object_met_flags + x, 0);
        return PUSHES;
    }
    if (speed == 0) {
        if ((rd8(map_has_fights) & FIGHTS_HERE) && rd8(object_recharge + x) == 0) {
            return STANDS_ARMED;
        }
        return STANDS;
    }
    if (rd8(map_has_fights) & FIGHTS_HERE) {
        u8 charge = rd8(hero_charge_step + x);
        charge |= rd8(hero_charge_level + x);
        if (charge != 0) {
            return CREEPS;
        }
    }
    return (speed & SIZE) < RUNS_FROM ? WALKS : RUNS;
}

/*
 * @routine C0:D482 ObjectWalkAnimation
 * WHAT IT DOES: Turns a hero to where he goes and chooses his animation, and slows
 * down one with certain ailments.
 * HOW: An object that is no hero, and a hero who is busy, walks by a script or has
 * one of the ailments $4160, only has his meeting forgotten. An animation at $2F
 * goes before all others. With ailment bit 15 the speed is held to 2, with
 * bit 2 or 10 to 1, not while $FF is set; the first then has animation 0 or 1, bit
 * 10 always 4, and bit 2 has 4 while he moves. Without ailments a hero
 * who has met something keeps on pushing (8); else he stands (0, and 3 with the
 * weapon ready where there are fights), walks (1), runs from speed 3 on (2), or
 * moves while his weapon recharges or is charged (4). Bits 4 and 5 at $1D keep him
 * from turning once.
 * WAITS: no.
 * Entry: the step laid out from $10 to $1F. Exit: the speeds in $1E and $1F.
 */
void ObjectWalkAnimation(void)
{
    enum { NO_TURN = 0x30, OUT_OF_ACTION = 0x4160, SLOWED = 0x8404 };
    enum { SLOWED_TO_TWO = 0x80, SLOWED_TO_ONE = 0x04, ANIMATION_SLOW = 4 };

    u16 x = rd16(work_a);
    if (x >= FIRST_OBJECT) {
        ObjectForgetMeeting(x);
        return;
    }
    u8 busy = rd8(object_deed + x);
    busy |= rd8(object_effect + x);
    if (busy != 0) {
        ObjectForgetMeeting(x);
        return;
    }
    u8 animation = rd8(object_set_animation + x);
    if (animation != 0) {
        wr8(object_animation + x, animation);
        return;
    }
    if (rd8(object_walking + x) != 0) {
        ObjectForgetMeeting(x);
        return;
    }
    u16 ailments = rd16(actor_condition_now + x);
    if (ailments & OUT_OF_ACTION) {
        ObjectForgetMeeting(x);
        return;
    }

    if (!(ailments & SLOWED)) {
        u8 turning = rd8(hero_buttons + x);
        if (turning & NO_TURN) {
            wr8(hero_buttons + x, turning & 0x80);
        } else {
            face_by_speed(x);
        }
        wr8(object_animation + x, usual_animation(x));
        return;
    }

    if (rd8(leave_state) == 0) {
        if (rd8(actor_condition_now + 1 + x) & SLOWED_TO_TWO) {
            hold_down(work_o, 2);
            hold_down(work_p, 2);
        }
        u8 either = rd8(actor_condition_now + x);
        either |= rd8(actor_condition_now + 1 + x);
        if (either & SLOWED_TO_ONE) {
            hold_down(work_o, 1);
            hold_down(work_p, 1);
        }
    }
    face_by_speed(x);
    u8 high = rd8(actor_condition_now + 1 + x);
    if (!(high & SLOWED_TO_TWO) && (high & SLOWED_TO_ONE)) {
        wr8(object_animation + x, ANIMATION_SLOW);
        return;
    }
    u8 moves = rd8(work_o);
    moves |= rd8(work_p);
    if (moves == 0) {
        animation = 0;
    } else {
        animation = high & SLOWED_TO_TWO ? 1 : ANIMATION_SLOW;
    }
    wr8(object_animation + x, animation);
}
