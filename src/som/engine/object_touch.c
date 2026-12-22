/* The heroes and what they meet: distances, talking, standing in the way, pushing, and blows. */
#include "som.h"

enum {
    RECORD = 0x200, HERO_FIRST = 0, HERO_SECOND = 0x200, HERO_THIRD = 0x400,
    ENEMY_FIRST = 0x600, ENEMY_SECOND = 0x800, ENEMIES_END = 0xC00, OBJECTS_END = 0x1800
};

/* How an object's event is started, in bits 4 to 6 of its event word's high byte. */
enum { STARTS_NEAR = 0x10, STARTS_AT_TOUCH = 0x20, STARTS_FACE_TO_FACE = 0x30, STARTS_HOW = 0x70 };
enum { CAN_BE_PUSHED = 0x80 };

/* object_met_flags: what the movement of an object runs into. */
enum { MET_ACROSS = 0x01, MET_DOWN = 0x02, PUSH_ACROSS = 0x04, PUSH_DOWN = 0x08, MET_PUSHABLE = 0x80 };

/* Gaps between two bodies, in dots. */
enum { GAP_MOST = 0x80, GAP_NEAR = 0x18, GAP_BESIDE = 0x08, GAP_TOUCH = 0x03 };

static u8 opposite(u8 facing)
{
    return facing < 2 ? facing ^ 0x01 : facing ^ 0x80;
}

/* One bit for each of the three heroes: 1, 2, 4. */
static u8 hero_bit(u16 hero)
{
    return HI(hero) != 0 ? HI(hero) : 1;
}

/*
 * @routine C1:CD4E ObjectMeetAll
 * WHAT IT DOES: Compares the three heroes with all other objects, once a
 * frame, and starts the event of one that was touched or spoken to.
 * HOW: Nothing is done while the map changes ($FF) or the game stands still
 * ($F1). With bit 7 of $5C another bank does the work. Else each hero is
 * compared; an event found lies at $0E, with its hero at $1C and its object at
 * $1E. The hero becomes the led one, and the object is turned to face him and
 * stopped, unless the event belongs to the ground (bit 15).
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectMeetAll(void)
{
    wr16(work_i, rd16(map_wrap_width) >> 1);
    wr16(work_k, rd16(map_wrap_height) >> 1);
    wr16(scratch_o, 0);

    if (rd8(leave_state) & 0xC0) {
        return;
    }
    if (rd8(hold_marks) & 0x80) {
        return;
    }
    if (rd8(boss_flags) & 0x80) {
        ActorDoorBarHeroes();
        return;
    }
    if (rd8(event_flags + 1) & 1) {
        return;
    }
    wr8(strike_bit_or_brightness, 0x11);
    ObjectMeetHero(HERO_FIRST);
    ObjectMeetHero(HERO_SECOND);
    ObjectMeetHero(HERO_THIRD);

    if (rd8(event_state) != 0) {
        return;
    }
    u16 event = rd16(scratch_o);
    if (event == 0) {
        return;
    }
    u16 hero = rd16(work_m);
    u16 other = rd16(work_o);
    wr16(led_hero, hero);
    wr16(event_object, other);
    if (event < 0x8000) {
        u8 facing = rd8(object_facing + hero);
        wr8(object_facing + other, opposite(facing));
        wr16(object_speed_x + other, 0);
        wr16(object_rise + other, 0);
    }
    (void)EventStartFar(rd16(scratch_o) & 0x0FFF, other, false);
}

/* Whether an object is in play and on a level where the hero can meet it. */
static bool can_meet(u16 hero, u16 other)
{
    u8 state = rd8(object_state + other);
    if (state == 0 || (state & 0x80)) {
        return false;
    }
    u8 planes = rd8(object_plane + hero);
    planes ^= rd8(object_plane + other);
    return !(planes & 0x80) && (planes & 3) != 3;
}

/*
 * @routine C1:CDCD ObjectMeetHero
 * WHAT IT DOES: Compares one hero with the objects he can meet.
 * HOW: Where there is no fighting (bit 7 of $ED clear), only a hero led by a
 * player is compared, with all nine records behind the heroes'. Where there is,
 * his weapon is first tried on the ground, then the three enemies are gone
 * through. $50 and $51 hold the bit of the enemy and of the hero, one in each
 * half: the marks of who has already struck whom.
 * WAITS: no.
 * Entry: the hero's record. Exit: nothing.
 */
void ObjectMeetHero(u16 hero)
{
    u8 state = rd8(object_state + hero);
    if (state == 0 || (state & 0x80)) {
        return;
    }
    u8 out = rd8(object_look_flags + hero);
    out |= rd8(actor_condition_now + 1 + hero);
    if (out & 0x80) {
        return;
    }

    if (!(rd8(map_has_fights) & 0x80)) {
        if (rd8(object_player + hero) == 0) {
            return;
        }
        for (u16 other = ENEMY_FIRST; other < OBJECTS_END; other += RECORD) {
            if (can_meet(hero, other)) {
                ObjectMeetPeaceful(hero, other);
            }
        }
        return;
    }

    if (rd8(changed_field_layer) == 0 && rd8(object_weapon_size + hero) != 0) {
        MapStrikeField(hero);
    }
    wr8(enemy_strike_bit, 0x11);
    for (u16 other = ENEMY_FIRST; other < ENEMIES_END; other += RECORD) {
        if (can_meet(hero, other)) {
            ObjectMeetEnemy(hero, other);
        }
        wr8(enemy_strike_bit, (u8)(rd8(enemy_strike_bit) << 1));
    }
    wr8(strike_bit_or_brightness, (u8)(rd8(strike_bit_or_brightness) << 1));
}

/*
 * @routine C1:CE59 ObjectMeetPeaceful
 * WHAT IT DOES: Compares a hero with an object where there is no fighting.
 * HOW: Ten dots as the width of both bodies, then ObjectMeet.
 * WAITS: no.
 * Entry: the hero's record and the object's. Exit: nothing.
 */
void ObjectMeetPeaceful(u16 hero, u16 other)
{
    wr16(scratch_e, 0x000A);
    ObjectMeet(hero, other);
}

/*
 * @routine C1:CE62 ObjectMeetEnemy
 * WHAT IT DOES: Compares a hero with an enemy.
 * HOW: The width of both bodies is ten dots and four more for each step of the
 * enemy's size, then ObjectMeet.
 * WAITS: no.
 * Entry: the hero's record and the enemy's. Exit: nothing.
 */
void ObjectMeetEnemy(u16 hero, u16 other)
{
    u8 size = rd8(object_shadow_size + other) & 3;
    wr8(scratch_e, (u8)((size << 2) + 0x0A));
    wr8(scratch_f, 0);
    ObjectMeet(hero, other);
}

/* How far two objects are apart in one direction, less the room their bodies
   take, 128 at most. The shorter way round the map counts. `turns` counts the
   changes of sign: odd when the hero is on the side of the smaller numbers. */
static u16 gap_between(u32 place, u16 hero, u16 other, u32 half, u32 whole,
                       u32 turns, u32 distance, u16 bodies)
{
    u16 apart = rd16(place + hero);
    apart -= rd16(place + other);
    if (apart & 0x8000) {
        apart = (u16)-apart;
        inc16(turns);
    }
    if (apart >= rd16(half)) {
        apart = (u16)(rd16(whole) - apart);
        inc16(turns);
    }
    wr16(distance, apart);
    if (apart < bodies) {
        return 0;
    }
    apart -= bodies;
    return apart < GAP_MOST ? apart : GAP_MOST;
}

/* Leaves the gaps and the sides in the object's record, in a place for each hero. */
static void tell_gaps(u32 sides_at, u32 gaps_at, u16 other, u8 sides)
{
    wr8(sides_at + other, sides);
    wr16(gaps_at + other, rd16(scratch_i));
}

/* The hero is out of reach: both his marks in the object's record go. */
static void forget_near_and_touch(u16 hero, u16 other)
{
    u8 bit = hero_bit(hero);
    wr8(scratch_a, bit);
    bit = (u8)(bit << 3) | rd8(scratch_a);
    wr8(object_near_marks + other, (u8)~bit & rd8(object_near_marks + other));
}

static void forget_touch(u16 hero, u16 other)
{
    u8 bit = (u8)(hero_bit(hero) << 3);
    wr8(object_near_marks + other, (u8)~bit & rd8(object_near_marks + other));
}

/* Whether a speed is not 0 and its sign against the hero's side is as wanted. */
static bool goes_toward(u8 speed, u32 side, u8 wanted)
{
    if (speed == 0) {
        return false;
    }
    return ((speed ^ rd8(side)) & 0x80) == wanted;
}

/* A hero who walks into the object is stopped; if it can be pushed, it is set
   moving his way as well. */
static void stop_hero(u16 hero, u16 other, u32 speed_at, u32 side, u8 met, u32 pushed_at, u8 push)
{
    if (!goes_toward(rd8(speed_at + hero), side, 0x80)) {
        return;
    }
    u8 flags = (rd8(scratch_c) & CAN_BE_PUSHED) | met;
    flags |= rd8(object_met_flags + hero);
    wr8(object_met_flags + hero, flags);
    if (rd8(scratch_c) & CAN_BE_PUSHED) {
        wr8(pushed_at + other, (rd8(speed_at + hero) & 0x80) | 1);
        set8(object_met_flags + other, push);
    }
}

/* An object that walks into the hero is stopped. */
static void stop_other(u16 other, u32 speed_at, u32 side, u8 met)
{
    if (goes_toward(rd8(speed_at + other), side, 0)) {
        set8(object_met_flags + other, met);
    }
}

static void stop_both(u16 hero, u16 other)
{
    stop_hero(hero, other, object_speed_x, scratch_g, MET_ACROSS, object_pushed_x, PUSH_ACROSS);
    stop_hero(hero, other, object_speed_y, scratch_h, MET_DOWN, object_pushed_y, PUSH_DOWN);
    stop_other(other, object_speed_x, scratch_g, MET_ACROSS);
    stop_other(other, object_speed_y, scratch_h, MET_DOWN);
}

/* A hero against an object that can be pushed: both go on at the pushing pace.
   If he does not walk into it, it is only stopped where it walks into him. */
static void push_one_way(u16 hero, u16 other, u32 speed_at, u32 side, u8 met, u32 pushed_at, u8 push)
{
    u8 speed = rd8(speed_at + hero);
    if (goes_toward(speed, side, 0x80)) {
        u8 pace = (speed & 0x80) | 1;
        wr8(pushed_at + other, pace);
        wr8(pushed_at + hero, pace);
        set8(object_met_flags + hero, MET_PUSHABLE | push);
        set8(object_met_flags + other, push);
    } else {
        stop_other(other, speed_at, side, met);
    }
}

/* Two bodies that touch without an event. */
static void bodies_meet(u16 hero, u16 other)
{
    if (!(rd8(object_height + other) & 0x80)) {
        return;
    }
    if (rd8(object_lift + hero) >= 0x18) {
        return;
    }
    if (rd8(object_lift + other) >= 0x18) {
        return;
    }
    if (rd8(scratch_c) & CAN_BE_PUSHED) {
        /* Not the one whose event ran last, nor one that is held where it is. */
        if (other == rd16(event_object) || (rd8(object_effect + other) & 0x80)) {
            clear8(scratch_c, CAN_BE_PUSHED);
        }
    }
    u8 gaps = rd8(scratch_i);
    gaps |= rd8(scratch_i + 1);
    if (gaps == 0) {
        stop_both(hero, other);
        return;
    }
    if (rd8(scratch_c) & CAN_BE_PUSHED) {
        push_one_way(hero, other, object_speed_x, scratch_g, MET_ACROSS, object_pushed_x, PUSH_ACROSS);
        push_one_way(hero, other, object_speed_y, scratch_h, MET_DOWN, object_pushed_y, PUSH_DOWN);
        wr16(object_pusher + other, hero);
    }
}

/* The object's event is the one to start, unless this frame already has one.
   Then the original comes to its stopping code with a wide accumulator, which
   changes nothing. */
static void want_event(u16 hero, u16 other)
{
    if (rd16(scratch_o) != 0) {
        return;
    }
    wr16(scratch_o, rd16(object_event + other) & 0x0FFF);
    wr16(work_o, other);
    wr16(work_m, hero);
}

/*
 * @routine C1:CE72 ObjectMeet
 * WHAT IT DOES: Compares a hero with another object: how far apart they are,
 * whether one strikes the other, whether an event starts, and whether they
 * stop or push each other.
 * HOW: The gaps across and down, 128 at most and the short way round the map,
 * go to $08 and $09, the sides to bit 7 of $06 and $07 (set: the hero is on the
 * left or above). They are kept in the object's record for each hero, for its
 * own decisions. Then, where there is fighting, the blows are compared. From 24
 * dots on nothing more happens. An event comes from being near, from a touch,
 * or from a touch face to face, and only once until the hero has gone away; the
 * marks for that are in bits 0 to 5 of the record's byte $4E. Two that touch are
 * stopped where they walk into each other, and an object that can be pushed is
 * set moving. Original bug: when an event is already wanted in the same
 * frame, the code that stops both runs with a wide accumulator. It then either
 * changes nothing, as the C does there, or, for some who walk into each other,
 * runs into bytes that are not instructions and is lost.
 * WAITS: no.
 * Entry: the hero's record and the object's; $04 the width of both bodies, $18
 * and $1A half the map's size. Exit: nothing.
 */
void ObjectMeet(u16 hero, u16 other)
{
    wr16(scratch_g, 0);
    u16 bodies = rd16(scratch_e);
    u16 gap = gap_between(object_x, hero, other, work_i, map_wrap_width, scratch_g, scratch_k, bodies);
    wr16(scratch_i, gap);
    gap = gap_between(object_y, hero, other, work_k, map_wrap_height, scratch_h, scratch_k + 1, 0x0008);
    wr8(scratch_i + 1, LO(gap));

    /* An odd count of turns becomes bit 7. */
    u8 turns = rd8(scratch_h);
    wr8(scratch_h, turns >> 1);
    wr8(scratch_h, (u8)(turns << 7) | rd8(scratch_h) >> 1);
    turns = rd8(scratch_g);
    u8 sides = (u8)(turns << 7) | turns >> 2;
    wr8(scratch_g, sides);
    sides = (sides >> 1 | rd8(scratch_h)) & 0xC0;
    if (hero == HERO_FIRST) {
        tell_gaps(object_sides_first, object_gaps_first, other, sides);
    } else if (hero == HERO_SECOND) {
        tell_gaps(object_sides_second, object_gaps_second, other, sides);
    } else {
        tell_gaps(object_sides_third, object_gaps_third, other, sides);
    }

    u8 gaps = rd8(scratch_i);
    gaps |= rd8(scratch_i + 1);
    if (gaps & 0x80) {
        forget_near_and_touch(hero, other);
        return;
    }
    if (rd8(map_has_fights) & 0x80) {
        ObjectStrike(hero, other);
    }
    if (rd8(scratch_i) >= GAP_NEAR || rd8(scratch_i + 1) >= GAP_NEAR) {
        forget_near_and_touch(hero, other);
        return;
    }

    u8 event_kind = rd8(object_event + 1 + other);
    wr8(scratch_c, event_kind);
    if ((event_kind & STARTS_HOW) == STARTS_NEAR && rd8(object_player + hero) != 0) {
        if (ObjectMarkTouch(hero, other, false)) {
            want_event(hero, other);
            return;
        }
    }
    if (rd8(scratch_i) >= GAP_BESIDE || rd8(scratch_i + 1) >= GAP_BESIDE) {
        forget_touch(hero, other);
        return;
    }

    /* In the way he faces they have to touch; to the side they have to overlap. */
    bool faces_down_or_up = rd8(object_facing + hero) < 2;
    if (rd8(faces_down_or_up ? scratch_i : (scratch_i + 1)) != 0) {
        return;
    }
    if (rd8(faces_down_or_up ? (scratch_i + 1) : scratch_i) >= GAP_TOUCH) {
        return;
    }

    u8 how = rd8(scratch_c) & STARTS_HOW;
    if (how == STARTS_AT_TOUCH) {
        if (rd8(object_player + hero) != 0 && ObjectMarkTouch(hero, other, true)) {
            want_event(hero, other);
            return;
        }
    } else if (how == STARTS_FACE_TO_FACE) {
        u8 back = opposite(rd8(object_facing + hero));
        if (back != rd8(object_facing + other)) {
            stop_both(hero, other);
            return;
        }
        if (rd8(object_player + hero) != 0 && ObjectMarkTouchFacing(hero, other)) {
            want_event(hero, other);
            return;
        }
    }
    bodies_meet(hero, other);
}

/*
 * @routine C1:D107 ObjectMarkTouchFacing
 * WHAT IT DOES: Marks that a hero touches an object, if he looks at it.
 * HOW: His facing (0 up, 1 down, 2 right, else left) has to agree with the side
 * he stands on; then ObjectMarkTouch.
 * WAITS: no.
 * Entry: the hero's record and the object's; the sides in $06 and $07. Exit:
 * true when he looks at it and the mark is new.
 */
bool ObjectMarkTouchFacing(u16 hero, u16 other)
{
    u8 facing = rd8(object_facing + hero);
    bool looks;

    if (facing == 0) {
        looks = !(rd8(scratch_h) & 0x80);
    } else if (facing == 1) {
        looks = (rd8(scratch_h) & 0x80) != 0;
    } else if (facing == 2) {
        looks = (rd8(scratch_g) & 0x80) != 0;
    } else {
        looks = !(rd8(scratch_g) & 0x80);
    }
    return looks && ObjectMarkTouch(hero, other, true);
}

/*
 * @routine C1:D12C ObjectMarkTouch
 * WHAT IT DOES: Marks in an object's record that a hero is near it or touches
 * it, and tells whether that is new.
 * HOW: Bits 0 to 2 for near and 3 to 5 for touching, one for each hero. A mark
 * that stands keeps the object's event from starting again.
 * WAITS: no.
 * Entry: the hero's record and the object's, true for touching. Exit: true when
 * the mark was not there.
 */
bool ObjectMarkTouch(u16 hero, u16 other, bool touches)
{
    u8 bit = hero_bit(hero);
    if (touches) {
        bit = (u8)(bit << 3);
    }
    wr8(scratch_a, bit);
    if (bit & rd8(object_near_marks + other)) {
        return false;
    }
    bit = rd8(scratch_a);
    wr8(object_near_marks + other, bit | rd8(object_near_marks + other));
    return true;
}

/* Whether one kind of blow of this object at that one is already marked. */
static bool has_struck(u32 bit_at, u8 half, u16 who)
{
    u8 bit = rd8(bit_at) & half;
    return (bit & rd8(object_strike_marks + who)) != 0;
}

static void mark_struck(u32 bit_at, u8 half, u16 who)
{
    u8 bit = rd8(bit_at) & half;
    wr8(object_strike_marks + who, bit | rd8(object_strike_marks + who));
}

/* Whether the weapon's box at $14 meets a box of the other: the size of that
   first, and none is no box. */
static bool weapon_meets(u32 size_at, u32 place_at)
{
    u16 size = rd16(size_at);
    if (size == 0) {
        return false;
    }
    wr16(work_c, size);
    wr16(work_a, rd16(place_at));
    return !ObjectBoxesApart();
}

static void mark_hit_by(u16 struck, u8 bit)
{
    wr8(object_hit_by + struck, bit | rd8(object_hit_by + struck));
}

static void turn_sides(void)
{
    wr16(scratch_g, rd16(scratch_g) ^ 0x8080);
}

/*
 * @routine C1:D14A ObjectStrike
 * WHAT IT DOES: Finds out whether a hero's weapon hits an enemy or the enemy's hits him.
 * HOW: A weapon is there when its box has a size. The hero's is compared with
 * the enemy's weapon (sound $80), the enemy's first box (a hit) and its second
 * box (sound $81); then the sides are changed about and the enemy's weapon is
 * compared with the hero's two boxes. Each blow counts once: byte $5A of the
 * striker's record marks whom he has hit in the low half and whose weapon or
 * second box he has met in the high half, with the bits of $50 and $51. Who was
 * hit gets a bit for the striker in byte $59.
 * WAITS: no.
 * Entry: the hero's record and the enemy's; the sides in $06 and $07. Exit: nothing.
 */
void ObjectStrike(u16 hero, u16 enemy)
{
    enum { HIT = 0x0F, NO_HIT = 0xF0, SOUND_WEAPONS = 0x80, SOUND_SECOND_BOX = 0x81 };

    u16 weapon = rd16(object_weapon_size + hero);
    if (weapon != 0) {
        wr16(work_g, weapon);
        wr16(object_now, rd16(object_held_box + hero));
        if (!has_struck(enemy_strike_bit, NO_HIT, hero) && weapon_meets(object_weapon_size + enemy, object_held_box + enemy)) {
            ObjectAskSound(SOUND_WEAPONS, hero);
            mark_struck(enemy_strike_bit, NO_HIT, hero);
        }
        if (!has_struck(enemy_strike_bit, HIT, hero) && weapon_meets(object_box_1 + 2 + enemy, object_box_1 + enemy)) {
            mark_hit_by(enemy, hero == HERO_FIRST ? 1 : hero == HERO_SECOND ? 2 : 4);
            mark_struck(enemy_strike_bit, HIT, hero);
        }
        if (!has_struck(enemy_strike_bit, NO_HIT, hero) && weapon_meets(object_box_2 + 2 + enemy, object_box_2 + enemy)) {
            ObjectAskSound(SOUND_SECOND_BOX, hero);
            mark_struck(enemy_strike_bit, NO_HIT, hero);
        }
    }

    turn_sides();
    weapon = rd16(object_weapon_size + enemy);
    if (weapon != 0) {
        wr16(work_g, weapon);
        wr16(object_now, rd16(object_held_box + enemy));
        if (!has_struck(strike_bit_or_brightness, HIT, enemy) && weapon_meets(object_box_1 + 2 + hero, object_box_1 + hero)) {
            mark_hit_by(hero, enemy == ENEMY_FIRST ? 1 : enemy == ENEMY_SECOND ? 2 : 4);
            mark_struck(strike_bit_or_brightness, HIT, enemy);
        }
        if (!has_struck(strike_bit_or_brightness, NO_HIT, enemy) && weapon_meets(object_box_2 + 2 + hero, object_box_2 + hero)) {
            ObjectAskSound(SOUND_SECOND_BOX, hero);
            mark_struck(strike_bit_or_brightness, NO_HIT, enemy);
        }
    }
    turn_sides();
}
