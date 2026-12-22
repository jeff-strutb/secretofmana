/* Event orders for one hero or actor: joining and leaving, healing, walking, animations. */
#include "som.h"

enum { HERO_1 = 0, HERO_2 = 0x200, HERO_3 = 0x400, FIRST_ENEMY = 0x600 };

static u8 order_byte(u8 at)
{
    return rd8(rd24(event_pointer) + at);
}

/* Passes the order; the low byte of the new place is what the next one gets in Y. */
static u16 pass(u16 bytes)
{
    u16 next = (u16)(rd16(event_pointer) + bytes);
    wr16(event_pointer, next);
    return next;
}

static void pass_two(void)
{
    inc16(event_pointer);
    inc16(event_pointer);
}

/* Records of 512 bytes, counted from 1. */
static u16 record_of(u8 number)
{
    return (u16)((u8)((number - 1) * 2) << 8);
}

/* Whom an order means: 0 the led hero, from $80 on the actor the event belongs to, else a number. */
static u16 whom(void)
{
    u16 record = rd16(led_hero);
    u16 number = rd16(scratch_f) & 0x00FF;
    if (number != 0) {
        record = rd16(event_object);
        if (number < 0x80) {
            record = record_of((u8)number);
        }
    }
    return record;
}

/*
 * @routine C1:ECA0 EventOrderJoin
 * WHAT IT DOES: Event order $2B: a hero joins the party.
 * HOW: The low digit of the byte behind the order is his number from 0. He is put where the event's
 * actor stands, at rest, on the led hero's plane and turned towards him. Then his looks are loaded and
 * the status line is made again.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderJoin(void)
{
    u16 hero = (u16)((rd16(scratch_e) & 0x0F00) << 1);
    wr16(object_state + hero, 1);
    u16 actor = rd16(event_object);
    wr16(object_x + hero, rd16(object_x + actor));
    wr16(object_y + hero, rd16(object_y + actor));
    wr16(object_speed_x + hero, 0);
    wr16(object_rise + hero, 0);
    u16 led = rd16(led_hero);
    pass_two();
    wr8(object_plane + hero, rd8(object_plane + led));
    wr8(object_priority + hero, rd8(object_priority + led));
    wr8(object_tile + hero, rd8(object_tile + led));
    u8 facing = rd8(object_facing + led);
    wr8(object_facing + hero, facing < 2 ? facing ^ 1 : facing ^ 0x80);
    wr8(object_animated + hero, 0xFF);
    (void)ActorDoorScriptStart(rd8(object_body_kind + hero), hero);
    ScreenHealthRebuildShown();
}

/*
 * @routine C1:ED01 EventOrderLeave
 * WHAT IT DOES: Event order $2C: a hero leaves the party.
 * HOW: His record is put out of play. If a player led him, that player has no hero any more, and the
 * far routine gives him one again. Then the status line is made again.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderLeave(void)
{
    u16 hero = (u16)((rd16(scratch_e) & 0x0F00) << 1);
    wr16(object_state + hero, 0x80);
    pass_two();
    u8 player = rd8(object_player + hero);
    if (player != 0) {
        wr8(object_player + hero, 0);
        player = (u8)((player & 0x0F) - 1);
        if (player == 3) {
            player = 2;
        }
        wr8(DP(player_hero_bits, player), 0);
        (void)PartyJoinOrLeaveFar(0, player, 0, false);
    }
    ScreenHealthRebuildShown();
}

/* All hit points. */
static void heal(u16 hero)
{
    wr16(object_hit_points + hero, rd16(object_hit_points_most + hero));
}

/* All magic points. */
static void fill_magic(u16 hero)
{
    wr8(object_magic_points + hero, rd8(object_magic_points_most + hero));
}

/*
 * @routine C1:EDEF EventOrderHeal
 * WHAT IT DOES: Event order $2F: gives heroes back their hit points or magic points, or cures them.
 * HOW: Bits 6 and 7 of the byte behind the order say what: 0 hit points, bit 7 magic points, bit 6 alone
 * the cure. The rest says who: 0 the led hero, 1 to 3 one hero, more all three.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderHeal(void)
{
    struct r_y16_v out = { pass(2), false };
    u16 hero = rd16(led_hero);
    u8 what = rd8(scratch_f);
    u8 who = what & (what & 0x80 ? 0x7F : 0x3F);
    bool all = who >= 4;
    if (who != 0 && !all) {
        hero = record_of(who);
    }
    if (what & 0x80) {
        if (all) {
            fill_magic(HERO_1);
            fill_magic(HERO_2);
            fill_magic(HERO_3);
        } else {
            fill_magic(hero);
        }
    } else if (what < 0x40) {
        if (all) {
            heal(HERO_1);
            heal(HERO_2);
            heal(HERO_3);
        } else {
            heal(hero);
        }
    } else if (all) {
        out = EventCure(HERO_1, out.y, out.v);
        out = EventCure(HERO_2, out.y, out.v);
        out = EventCure(HERO_3, out.y, out.v);
    } else {
        out = EventCure(hero, out.y, out.v);
    }
    EventRun((u8)out.y);
}

/*
 * @routine C1:EE83 EventCure
 * WHAT IT DOES: Cures one hero.
 * HOW: Lets the routine for a thing that is used on somebody work with the number $FF.
 * WAITS: as that routine does.
 * Entry: x the hero's record, y and v handed through. Exit: y and v as that routine leaves them.
 */
struct r_y16_v EventCure(u16 x, u16 y, bool v)
{
    struct r_a16_x16_y16_v out = ObjectTurnBefell(0xFF, x, y, v);
    return (struct r_y16_v){ out.y, out.v };
}

/*
 * @routine C1:EFDF EventOrderShowHealth
 * WHAT IT DOES: Event order $35: shows the hit points as they are now.
 * HOW: Writes the status line again and ends the event's turn.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderShowHealth(void)
{
    inc16(event_pointer);
    (void)ScreenHealthShow(0, 0);
}

/*
 * @routine C1:EEA9 EventOrderAnimate
 * WHAT IT DOES: Event order $31: gives somebody an animation, for which the event can wait.
 * HOW: Starts it and goes on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderAnimate(void)
{
    struct r_x16_y8_v started = EventStartAnimation();
    EventRun(started.y);
}

/*
 * @routine C1:EEAF EventStartAnimation
 * WHAT IT DOES: Starts an animation of the led hero, of the event's actor or of an actor by number.
 * HOW: Behind the order stand who (0, from $80 on, or a number from 1) and the animation. The actor is
 * brought to rest, $1C of his record becomes $40, and $42 becomes 1 until he is done.
 * WAITS: no.
 * Entry: nothing. Exit: x the actor's record, y and v as the routine that brings him to rest leaves them.
 */
struct r_x16_y8_v EventStartAnimation(void)
{
    wr8(scratch_c, order_byte(2));
    u16 next = pass(3);
    u16 actor = whom();
    u16 number = rd16(scratch_f) & 0x00FF;
    bool numbered = number != 0 && number < 0x80;
    struct r_a16_y16_v rest = ObjectBringToRest(numbered ? actor : number, actor, next);
    wr8(object_deed + actor, 0x40);
    wr8(object_animation + actor, rd8(scratch_c));
    wr8(object_animated + actor, 0xFF);
    wr8(object_event_waits + actor, 1);
    return (struct r_x16_y8_v){ actor, (u8)rest.y, rest.v };
}

/*
 * @routine C1:EFD1 EventOrderAnimateFree
 * WHAT IT DOES: Event order $34: gives somebody an animation for which the event cannot wait.
 * HOW: As the order $31, but with $30 in $1C of the record and nothing to wait for in $42.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderAnimateFree(void)
{
    struct r_x16_y8_v started = EventStartAnimation();
    wr8(object_deed + started.x, 0x30);
    wr8(object_event_waits + started.x, 0);
    EventRun(started.y);
}

/*
 * @routine C1:EEEA EventOrderWalk
 * WHAT IT DOES: Event order $32: lets somebody walk, or only turn.
 * HOW: Behind the order stand who (0, from $80 on, or a number from 1) and a byte with the direction in
 * its top two bits, up, down, right, left, and the number of frames. With no frames the actor turns
 * without moving. Speeds are 2, with bit 7 for up and left. An actor who is no hero gets the walking
 * animation too, or the standing one if he only turns; one with bit 5 or 6 of $71 set always the
 * standing one, and with bit 6 he always faces up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderWalk(void)
{
    enum { UP = 0x00, DOWN = 0x40, RIGHT = 0x80, SPEED = 0x02, BACK = 0x80 };

    wr8(scratch_a, order_byte(2));
    u16 next = pass(3);
    u16 actor = rd16(led_hero);
    u8 who = rd8(scratch_f);
    if (who & 0x80) {
        actor = rd16(event_object);
    } else if (who != 0) {
        actor = record_of(who);
    }
    wr8(object_deed + actor, 0);
    wr8(object_slant + actor, 0);

    wr8(scratch_b, 0xFF);
    u8 frames = rd8(scratch_a) & 0x3F;
    if (frames == 0) {
        wr8(scratch_b, 0);
        frames = 1;
    }
    wr8(object_stun + actor, frames);
    wr8(object_walking + actor, 0);
    wr8(object_event_waits + actor, 1);

    u8 across = 0, down = 0, facing;
    switch (rd8(scratch_a) & 0xC0) {
    case UP:
        down = SPEED | BACK;
        facing = 0;
        break;
    case DOWN:
        down = SPEED;
        facing = 1;
        break;
    case RIGHT:
        across = SPEED;
        facing = 2;
        break;
    default:
        across = SPEED | BACK;
        facing = 0x82;
        break;
    }
    u8 moves = rd8(scratch_b);
    wr8(object_speed_x + actor, across & moves);
    wr8(object_speed_y + actor, down & moves);
    wr8(object_facing + actor, facing);

    if (actor >= FIRST_ENEMY) {
        wr8(object_animated + actor, 0xFF);
        u8 fixed = rd8(object_body_traits + actor) & 0x60;
        if (fixed != 0) {
            if (fixed & 0x40) {
                wr8(object_facing + actor, 0);
            }
            wr8(object_animation + actor, 0);
        } else {
            wr8(object_animation + actor, rd8(scratch_b) & 1);
        }
    }
    EventRun(LO(next));
}

/*
 * @routine C1:F010 EventOrderSetValue
 * WHAT IT DOES: Event order $39: sets one of the values in somebody's record.
 * HOW: Behind the order stand who (0, from $80 on, or a number from 1), the place in the second half of
 * the record, and the value. The event's turn ends.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderSetValue(void)
{
    wr16(scratch_a, rd16(rd24(event_pointer) + 2));
    pass(4);
    wr16(scratch_c, whom());
    u16 place = (u16)((rd16(scratch_a) & 0x00FF) + 0x0100);
    place |= rd16(scratch_c);
    wr8(object_state + place, rd8(scratch_b));
}

/*
 * @routine C1:F04B EventOrderSetFrame
 * WHAT IT DOES: Event order $3A: shows one fixed frame of somebody for a time.
 * HOW: Behind the order stand who (0 the led hero, or a number from 1), the frame and the time. The
 * event's turn ends.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderSetFrame(void)
{
    wr16(scratch_a, rd16(rd24(event_pointer) + 2));
    pass(4);
    u16 actor = rd16(led_hero);
    u16 number = rd16(scratch_f) & 0x00FF;
    if (number != 0) {
        number = (u16)((number - 1) * 2);
        actor = W(LO(number), HI(number));
    }
    wr16(object_forced_frame + actor, rd16(scratch_a));
}
