/* What a thrown or shot weapon does each frame: it flies, meets the other side, lands or comes back. */
#include "som.h"

/* A missile's kind, at $D000: what stands above the low three bits is time until it starts. */
enum { NOT_STARTED = 0xF8, FULL_LENGTH = 2, COMES_BACK = 3, ONE_WAIT = 8 };
/* The low bits of $D001, the way it flies: bit 1 across, bit 0 downwards or to the left. */
enum { WAY = 0x03, ACROSS = 2, DOWN_OR_LEFT = 1 };
enum { OUT_OF_SPEED = 0xFF, LIES_FOR = 8, NEXT_PICTURE = 2 };
/* Records of objects: three heroes, then three others, $200 bytes each. */
enum { RECORD = 0x200, FIRST_OPPONENT = 0x600 };
enum { MISSILE = 0x10, IN_REACH = 0x60, CAUGHT = 8 };

static u16 size_of(u16 difference)
{
    return difference & 0x8000 ? (u16)-difference : difference;
}

/* The object's distance across from the missile's place on the screen. */
static u16 off_across(u16 object)
{
    u16 across = rd16(object_screen_x + object);
    return (u16)(across - rd16(scratch_e));
}

/* The same down, from the object's body in the air; `more` is one line taken away besides. */
static u16 off_down(u16 object, u16 more)
{
    u16 height = rd16(object_height + object) & 0x007F;
    height = (u16)(height + rd16(object_lift + object));
    u16 line = (u16)(rd16(object_screen_y + object) - height - more);
    return (u16)(line - rd16(scratch_g));
}

/* A place moved on, brought back onto a map that joins up with itself. */
static u16 moved_on(u16 by, u32 place, u32 size)
{
    u16 at = (u16)(by + rd16(place));
    if (at >= rd16(size)) {
        at = (u16)(at - rd16(size));
    }
    return at;
}

/* A place moved by a negative step. The carry goes through both sums, as in the original. */
static u16 moved_back(u16 by, u32 place, u32 size, bool carry)
{
    u16 at = add16(by, rd16(place), &carry);
    if (at & 0x8000) {
        at = add16(at, rd16(size), &carry);
    }
    return at;
}

/* The missile has struck a wall or the ground: it lies there for a while, with its next picture. */
static void come_down(u16 missile)
{
    wr8(missile_lies_time + missile, LIES_FOR);
    wr8(missile_tile + missile, (u8)(rd8(missile_tile + missile) + NEXT_PICTURE));
}

/* Climbs or sinks by the step at $00 and turns that into lines on the screen. False: it is on the ground. */
static bool change_height(u16 missile)
{
    if (rd8(missile_arc + missile) & 0x80) {
        u8 height = rd8(missile_height + missile);
        u8 sinks = rd8(scratch_a);
        if (height < sinks) {
            return false;
        }
        wr8(missile_height + missile, (u8)(height - sinks));
        return true;
    }
    u8 climbs = rd8(scratch_a);
    climbs = (u8)(climbs + (climbs >> 1));
    wr8(scratch_a, climbs);
    u16 height = (u16)(climbs + rd8(missile_height + missile));
    wr8(missile_height + missile, (u8)height);
    if (height <= 0xFF) {
        wr8(scratch_a, (u8)-climbs);
    }
    return true;
}

/*
 * @routine C2:C221 WeaponMissilesStep
 * WHAT IT DOES: Moves the up to three missiles an object has in the air, and ends its attack when none is
 * left.
 * HOW: The missiles are records of 16 bytes from $D000 on, 64 bytes for each object, so an eighth of the
 * object's own offset. When all three are free, or the object is under a spell (bit 7 of $E060), the
 * attack is over: the charge is gone and the weapon recharges for 50 frames and half of what the agility
 * lacks to 100.
 * WAITS: no.
 * Entry: the object's record. Exit: the record, and the offset of the missile looked at last.
 */
struct r_x16_y16 WeaponMissilesStep(u16 owner)
{
    u16 missile = owner >> 3;

    u8 flying = rd8(missile_kind + missile);
    flying |= rd8(second_missile + missile);
    flying |= rd8(third_missile + missile);
    if (flying == 0 || (rd8(object_effect + owner) & 0x80)) {
        wr8(object_missiles_fly + owner, 0);
        wr8(actor_charge + owner, 0);
        u8 lacking = (u8)(100 - rd8(actor_agility + owner));
        wr8(object_recharge + owner, (u8)((lacking >> 1) + 50));
        return (struct r_x16_y16){ owner, missile };
    }

    owner = WeaponMissileStep(owner, missile);
    missile = (u16)(missile + MISSILE);
    owner = WeaponMissileStep(owner, missile);
    missile = (u16)(missile + MISSILE);
    owner = WeaponMissileStep(owner, missile);
    return (struct r_x16_y16){ owner, missile };
}

/*
 * @routine C2:C26C WeaponMissileStep
 * WHAT IT DOES: One frame of one missile.
 * HOW: A missile that has not started only counts down; one that lies on the ground vanishes after eight
 * frames. Else it is looked whether it meets somebody or something. $D008 and $D009 are the time in the
 * air, sped up by $D00A and held at 255: the first slows the missile down along a quarter of a sine wave
 * from 8 dots a frame, the second gives the climb of up to 4, less at the top. A climb counts one and a
 * half times and falls again in the second half. Kinds from 3 on, which come back, keep their height. On a
 * map that joins up with itself the place is brought back into it. Upwards a missile goes one dot a frame
 * further than the other ways, as the original has no carry there.
 * WAITS: no.
 * Entry: the owner's record, the missile. Exit: the owner's record.
 */
u16 WeaponMissileStep(u16 owner, u16 missile)
{
    u8 kind = rd8(missile_kind + missile);
    if (kind == 0) {
        return owner;
    }
    if (kind & NOT_STARTED) {
        wr8(missile_kind + missile, (u8)(kind - ONE_WAIT));
        return owner;
    }
    u8 lies = rd8(missile_lies_time + missile);
    if (lies != 0) {
        lies--;
        wr8(missile_lies_time + missile, lies);
        if (lies == 0) {
            wr8(missile_kind + missile, 0);
        }
        return owner;
    }

    struct r_x16_c_drop met = WeaponMissileMeet(owner, missile);
    owner = met.x;
    if (met.drop) {
        return owner;
    }
    if (met.c) {
        come_down(missile);
        return owner;
    }
    u8 wall = ObjectShotOverGround(owner, missile);
    if (wall >= rd8(missile_height + missile)) {
        come_down(missile);
        return owner;
    }

    u16 time = rd8(missile_time + missile);
    time = (u16)(time + rd8(missile_time_step + missile));
    if (time > 0xFF) {
        wr8(missile_time_step + missile, 0);
        time = 0xFF;
    }
    wr8(missile_time + missile, (u8)time);
    u16 arc = rd8(missile_arc + missile);
    arc = (u16)(arc + rd8(missile_time_step + missile));
    if (arc > 0xFF) {
        arc = 0xFF;
    }
    wr8(missile_arc + missile, (u8)arc);

    u16 from_ground = arc < 0x80 ? arc : arc ^ 0xFF;
    wr16(scratch_a, rd16(quarter_sine + from_ground * 4u) >> 6);
    u16 slowed = rd16(quarter_sine + rd8(missile_time + missile) * 2u) >> 5;
    wr8(scratch_b, (u8)(8 - slowed));
    wr8(scratch_a, (u8)(4 - rd8(scratch_a)));

    bool keeps_height = rd8(missile_kind + missile) >= COMES_BACK;
    if (!keeps_height && !change_height(missile)) {
        come_down(missile);
        return owner;
    }

    u8 way = rd8(missile_way + missile) & WAY;
    if (way >= ACROSS) {
        if (!keeps_height) {
            u8 lines = rd8(scratch_a);
            u16 line = lines & 0x80 ? moved_back(0xFF00 | lines, missile_y + missile, map_wrap_height, false)
                                    : moved_on(lines, missile_y + missile, map_wrap_height);
            wr16(missile_y + missile, line);
        }
        u16 step = rd8(scratch_b);
        u16 column = way & DOWN_OR_LEFT ? moved_back((u16)~step, missile_x + missile, map_wrap_width, true)
                                        : moved_on(step, missile_x + missile, map_wrap_width);
        wr16(missile_x + missile, column);
    } else {
        u16 step = rd8(scratch_b);
        u16 line = way & DOWN_OR_LEFT ? moved_on(step, missile_y + missile, map_wrap_height)
                                      : moved_back((u16)~step, missile_y + missile, map_wrap_height, false);
        wr16(missile_y + missile, line);
    }
    return owner;
}

/*
 * @routine C2:C526 WeaponMissileMeet
 * WHAT IT DOES: Looks whether a missile meets an opponent, and brings one that comes back to its owner.
 * HOW: Works out the missile's place on the screen first. A kind from 3 on whose time in the air is up is
 * on its way back: it vanishes when it is within 8 dots of its owner and else flies towards him; the rest
 * of the missile's step is left out then. On its way out such a missile goes on after a hit.
 * WAITS: no.
 * Entry: the owner's record, the missile. Exit: the owner's record; c when it has hit and is to stop; drop
 * when the missile's step is over, c then as the way back leaves the carry.
 */
struct r_x16_c_drop WeaponMissileMeet(u16 owner, u16 missile)
{
    u16 a = WeaponMissileOnScreen(missile);
    u8 kind = rd8(missile_kind + missile);
    if (kind < COMES_BACK) {
        struct r_x16_c hit = WeaponMissileFindHit(W(HI(a), kind), owner, missile);
        return (struct r_x16_c_drop){ hit.x, hit.c, false };
    }
    u8 time = rd8(missile_time + missile);
    if (time == OUT_OF_SPEED) {
        if (!WeaponMissileAwayFromOwner(owner)) {
            wr8(missile_kind + missile, 0);
            return (struct r_x16_c_drop){ owner, false, true };
        }
        return (struct r_x16_c_drop){ owner, WeaponMissileReturn(owner, missile), true };
    }
    struct r_x16_c hit = WeaponMissileFindHit(W(HI(a), time), owner, missile);
    return (struct r_x16_c_drop){ hit.x, false, false };
}

/*
 * @routine C2:C54E WeaponMissileFindHit
 * WHAT IT DOES: Tries a missile on the three objects of the other side.
 * HOW: Heroes aim at the objects 3 to 5, the others at the heroes. The low bits of the owner's $E02E tell
 * whom this attack has met already, so nobody is struck twice; the first new one is marked there and ends
 * the search.
 * WAITS: no.
 * Entry: a its high byte is handed on, the owner's record, the missile. Exit: the owner's record, c when
 * one was hit.
 */
struct r_x16_c WeaponMissileFindHit(u16 a, u16 owner, u16 missile)
{
    enum { OPPONENTS = 3 };

    wr16(scratch_a, owner);
    u8 met = rd8(object_detour_and_hits + owner);
    u16 opponent = owner < FIRST_OPPONENT ? FIRST_OPPONENT : 0;

    for (int i = 0; i < OPPONENTS; i++) {
        if (!(met >> i & 1)) {
            struct r_a16_c hit = WeaponMissileTouches(W(HI(a), met >> (i + 1)), opponent, missile);
            a = hit.a;
            if (hit.c) {
                owner = rd16(scratch_a);
                set8(object_detour_and_hits + owner, HI(a));
                return (struct r_x16_c){ owner, true };
            }
        }
        opponent = (u16)(opponent + RECORD);
    }
    return (struct r_x16_c){ rd16(scratch_a), false };
}

/* The bit that stands for an object among its three: 1, 2 or 4, from the high byte of its record's offset. */
static u8 mark_of(u8 record_high)
{
    u8 mark = (u8)(record_high >= 6 ? record_high - 6 : record_high) & 0x0F;
    return mark != 0 ? mark : 1;
}

/*
 * @routine C2:C5B4 WeaponMissileTouches
 * WHAT IT DOES: Tells whether a missile touches one object, and marks the object as hit by the owner.
 * HOW: The object must be in play, on the missile's plane and have a box ($E0CA, half width and half
 * height). The boxes meet when twice the distance is less than the box and the missile's own size
 * together, 32 for the long kind and 16 for others, across and down. The owner is read from $0001, the
 * high byte of his record's offset.
 * WAITS: no.
 * Entry: a its high byte is handed on, the object's record, the missile. Exit: a in its high byte the
 * object's bit when it was hit, else what is left there; c when it was hit.
 */
struct r_a16_c WeaponMissileTouches(u16 a, u16 object, u16 missile)
{
    u8 state = rd8(object_state + object);
    if (state == 0 || (state & 0x80)) {
        return (struct r_a16_c){ W(HI(a), state), false };
    }
    u8 plane = rd8(object_plane + object);
    plane ^= rd8(missile_way + missile);
    if (plane & 0x80) {
        return (struct r_a16_c){ W(HI(a), plane), false };
    }

    u8 size = rd8(missile_kind + missile) == FULL_LENGTH ? 32 : 16;
    wr8(scratch_c, size);
    wr8(scratch_d, size);
    u16 box = rd16(object_box_1 + 2 + object);
    if (box == 0) {
        return (struct r_a16_c){ 0, false };
    }
    wr16(scratch_c, (u16)(box + rd16(scratch_c)));

    u16 apart = size_of(off_across(object));
    if (apart >= IN_REACH || (u8)(apart << 1) >= rd8(scratch_c)) {
        return (struct r_a16_c){ apart, false };
    }
    apart = size_of(off_down(object, 1));
    if (apart >= IN_REACH || (u8)(apart << 1) >= rd8(scratch_d)) {
        return (struct r_a16_c){ apart, false };
    }

    u8 mark = mark_of(HI(object));
    u8 hit_by = mark_of(rd8(scratch_b));
    hit_by |= rd8(object_hit_by + object);
    wr8(object_hit_by + object, hit_by);
    return (struct r_a16_c){ W(mark, hit_by), true };
}

/*
 * @routine C2:C64E WeaponMissileAwayFromOwner
 * WHAT IT DOES: Tells whether a missile on its way back is still away from its owner.
 * HOW: Less than 8 dots across and down is caught.
 * WAITS: no.
 * Entry: the owner's record. Exit: true when it is not there yet.
 */
bool WeaponMissileAwayFromOwner(u16 owner)
{
    if (size_of(off_across(owner)) >= CAUGHT) {
        return true;
    }
    return size_of(off_down(owner, 1)) >= CAUGHT;
}

/* A step of the given size towards something, or what is left when that is less than 8 dots. */
static u16 step_towards(u16 difference, u32 step)
{
    if (difference & 0x8000) {
        return difference >= 0xFFF8 ? difference : (u16)-rd16(step);
    }
    return difference < CAUGHT ? difference : rd16(step);
}

/* Adds a signed step to a place on a map that joins up with itself.
   Gives the carry of the last sum or compare. */
static bool add_step(u32 step, u32 place, u32 size)
{
    bool c = false;
    u16 by = rd16(step);
    u16 at = add16(by, rd16(place), &c);
    if (at & 0x8000) {
        c = false;
        at = add16(at, rd16(size), &c);
    } else {
        c = at >= rd16(size);
        if (c) {
            at = (u16)(at - rd16(size));
        }
    }
    wr16(place, at);
    return c;
}

/*
 * @routine C2:C681 WeaponMissileReturn
 * WHAT IT DOES: Flies a missile back towards its owner.
 * HOW: Its speed $D00A, set to 0 when it turned round, grows by 8 a frame as long as it stays in a byte;
 * the step is up to 8 dots along a quarter of a sine wave. Along the line it was thrown on it moves only
 * backwards, even when the owner has walked past it.
 * WAITS: no.
 * Entry: the owner's record, the missile. Exit: the carry of the last sum.
 */
bool WeaponMissileReturn(u16 owner, u16 missile)
{
    u8 speed = rd8(missile_time_step + missile);
    if (speed < 0xF8) {
        speed = (u8)(speed + 8);
    }
    wr8(missile_time_step + missile, speed);
    wr16(scratch_c, rd16(quarter_sine + speed * 2u) >> 5);

    wr16(scratch_a, step_towards(off_across(owner), scratch_c));
    wr16(scratch_c, step_towards(off_down(owner, 0), scratch_c));

    u8 way = rd8(missile_way + missile) & WAY;
    u32 line = way >= ACROSS ? scratch_a : scratch_c;
    bool to_smaller = way == 1 || way == 2;
    u16 along = rd16(line);
    if (((along & 0x8000) != 0) != to_smaller) {
        wr16(line, (u16)-along);
    }

    (void)add_step(scratch_c, missile_y + missile, map_wrap_height);
    return add_step(scratch_a, missile_x + missile, map_wrap_width);
}
