/* Shots that leave an object: making them. A shot has a record of 16 bytes at $7E:D000, three for each
 * object, 64 bytes from one object to the next: $0 kind in the low three bits and frames to wait above
 * them, $1 facing and in bit 7 the layer, $2 and $4 the place, $6 the height, $8 and $9 a phase that
 * swings it, $A how fast that goes, $B its first height, $C and $D the shape's shift, $E tile and
 * attributes. */
#include "som.h"

enum { FLIP_ACROSS = 0x40, FLIP_DOWN = 0x80 };      /* in the high byte of the attributes */
enum { WAIT_10 = 10 << 3, WAIT_20 = 20 << 3 };      /* frames to wait, in the kind's byte */

/*
 * @routine C2:BF1D ObjectShoot
 * WHAT IT DOES: Lets an object's shots fly, if it has a kind of shot and none under way.
 * HOW: The kind is at $D030 of its records. The first shot is made and copied to the other two places. With
 * a charge of 3 or more a second one starts 10 frames later, with 6 or more a third one 20 frames later.
 * Those of kind 2 go through their phase faster by 2 each.
 * WAITS: no.
 * Entry: the high byte of a, the object's record, y, the overflow flag. Exit: with shots under way their
 * number in a, y and the flag as given; else the shot's record in y, and a and the flag as the list of tiles
 * left them, or 0 beside that record's high byte in a where there is no kind of shot.
 */
struct r_a16_y16_v ObjectShoot(u16 a, u16 who, u16 y, bool v)
{
    u8 flying = rd8(object_missiles_fly + who);
    if (flying != 0) {
        return (struct r_a16_y16_v){ W(HI(a), flying), y, v };
    }
    u16 shot = who >> 3;
    u8 kind = rd8(object_second_shape + shot);
    if (kind == 0) {
        return (struct r_a16_y16_v){ W(HI(shot), 0), shot, v };
    }
    wr8(object_detour_and_hits + who, 0);
    inc8(object_missiles_fly + who);
    ObjectShotMake(kind, who, shot);
    ObjectShotCopy(shot);

    u8 charge = rd8(actor_charge + who);
    if (charge >= 3) {
        u8 first = rd8(missile_kind + shot);
        wr8(second_missile + shot, first | WAIT_10);
        if (charge >= 6) {
            wr8(third_missile + shot, first | WAIT_20);
        }
        if ((rd8(missile_kind + shot) & 7) == 2) {
            bool c = false;
            u8 pace = add8(rd8(missile_time_step + shot), 2, &c);
            wr8(second_missile + 10 + shot, pace);
            wr8(third_missile + 10 + shot, add8(pace, 2, &c));
        }
    }
    inc8(object_held_last_block + who);
    struct r_a16_v listed = ObjectShotTiles(who, shot);
    return (struct r_a16_y16_v){ listed.a, shot, listed.v };
}

/* The sum of two words, and whether it overflows as a signed one. */
static u16 sum_signed(u16 a, u16 b, bool *v)
{
    u16 sum = (u16)(a + b);
    *v = (~(a ^ b) & (a ^ sum)) >> 15 & 1;
    return sum;
}

/*
 * @routine C2:BF83 ObjectShotTiles
 * WHAT IT DOES: Puts the picture of the shot into the list of tiles that are sent for what the object holds.
 * HOW: A shape is eight tile numbers at the end of bank D4; kinds 1 and 2 have one for up and down and one
 * for the sides. A tile is 32 bytes in the object's room, which has 4096 from $2000 on; $FF stands for the
 * empty tile at $CB00. The eight addresses go behind the first 64 bytes of the list at $E06C.
 * WAITS: no.
 * Entry: the object's record, the shot's record. Exit: a 0, the overflow flag of the last sum.
 */
struct r_a16_v ObjectShotTiles(u16 who, u16 shot)
{
    enum { TILES = 8, NONE = 0xFF, EMPTY = 0xCB00 };

    wr16(scratch_k, who);
    u8 kind = rd8(missile_kind + shot);
    u16 list = rd16(object_held_tiles + who);
    u16 shape;
    if (kind == 1) {
        shape = rd8(object_facing + who) >= 2 ? 0xFFC8 : 0xFFD0;
    } else if (kind == 2) {
        shape = rd8(object_facing + who) >= 2 ? 0xFFD8 : 0xFFE0;
    } else if (kind == 3) {
        shape = 0xFFE8;
    } else if (kind == 4) {
        shape = 0xFFF0;
    } else {
        shape = 0xFFF8;
    }
    list = (u16)(list + 0x40);

    bool v;
    wr16(scratch_k, sum_signed((u16)(rd16(scratch_k) << 3), 0x2000, &v));
    for (int i = 0; i < TILES; i++) {
        u16 tile = rd16(held_picture_tiles + shape) & 0x00FF;
        u16 address = EMPTY;
        if (tile != NONE) {
            address = sum_signed((u16)(tile << 5), rd16(scratch_k), &v);
        }
        wr16(scratch_a + list, address);
        list = (u16)(list + 2);
        shape = (u16)(shape + 1);
    }
    return (struct r_a16_v){ 0, v };
}

/*
 * @routine C2:C000 ObjectShotCopy
 * WHAT IT DOES: Copies all but the kind of an object's first shot to the other two.
 * HOW: The first word overlaps with the next by a byte.
 * WAITS: no.
 * Entry: the first shot's record. Exit: nothing.
 */
void ObjectShotCopy(u16 shot)
{
    u16 word = rd16(missile_way + shot);
    wr16(second_missile + 1 + shot, word);
    wr16(third_missile + 1 + shot, word);
    for (int i = 0; i < 7; i++) {
        word = rd16(missile_x + shot);
        wr16(second_missile + 2 + shot, word);
        wr16(third_missile + 2 + shot, word);
        shot = (u16)(shot + 2);
    }
}

/*
 * @routine C2:C021 ObjectShotMake
 * WHAT IT DOES: Makes the record of a shot.
 * HOW: It faces as the object does; one that is turned over counts as facing left. The layer is bit 7 of
 * $E00B. Place, height and phase are left to three routines.
 * WAITS: no.
 * Entry: the kind, the object's record, the shot's record. Exit: nothing.
 */
void ObjectShotMake(u8 kind, u16 who, u16 shot)
{
    wr8(missile_kind + shot, kind);
    u8 facing = rd8(object_facing + who);
    if (facing & 0x80) {
        facing = 3;
    }
    wr8(missile_way + shot, facing);
    u8 layer = rd8(object_plane + who) & 0x80;
    wr8(missile_way + shot, layer | rd8(missile_way + shot));
    wr8(missile_time + shot, 0);
    wr8(missile_arc + shot, 0);
    ObjectShotPlace(who, shot);
    ObjectShotAddGround(shot);
    ObjectShotPhase(who, shot);
}

static void flip(u16 shot, u8 bits)
{
    wr8(missile_tile + 1 + shot, rd8(missile_tile + 1 + shot) ^ bits);
}

/* Shifts a place by a signed byte, on a map that joins up with itself. */
static void shift_place(u32 place, u8 by, u32 size)
{
    bool c = false;
    u16 at = add16((u16)(s8)by, rd16(place), &c);
    if (at & 0x8000) {
        at = add16(at, rd16(size), &c);
    } else if (at >= rd16(size)) {
        at = (u16)(at - rd16(size));
    }
    wr16(place, at);
}

/*
 * @routine C2:C04D ObjectShotPlace
 * WHAT IT DOES: Sets a shot where it leaves the object, turned the right way.
 * HOW: The tile is the $20th after that of the held picture. The height is the object's own with what
 * lifts it, and is taken off the place down, as the picture stands that much higher. To the sides
 * the shot starts 10 dots further on, up and down as well; the shifts of its shape and its height depend on
 * the kind. Shapes are drawn for one way and turned over for the other.
 * WAITS: no.
 * Entry: the object's record, the shot's record with kind and facing. Exit: nothing.
 */
void ObjectShotPlace(u16 who, u16 shot)
{
    u16 look = rd16(object_body_list_made + 2 + who) & 0x3000;
    look |= rd16(object_held_tile + who);
    wr16(missile_tile + shot, (u16)(look + 0x20));
    wr16(missile_x + shot, rd16(object_x + who));
    u16 height = rd16(object_height + who) & 0x007F;
    height = (u16)(height + rd16(object_lift + who));
    wr16(missile_height + shot, height);
    u16 down = (u16)(rd16(object_y + who) - height);
    if (down & 0x8000) {
        down = (u16)(down + rd16(map_wrap_height));
    }
    wr16(missile_y + shot, down);
    wr8(missile_first_height + shot, rd8(missile_height + shot));

    u8 kind = rd8(missile_kind + shot);
    u8 facing = rd8(missile_way + shot) & 3;
    u8 shift_across;
    u8 shift_down;
    if (facing >= 2) {
        if (kind == 1) {
            wr8(missile_sprite_shift + 1 + shot, 0xF8);
            shift_down = 0;
        } else if (kind == 2) {
            wr8(missile_sprite_shift + 1 + shot, 0xF4);
            shift_down = 0xF0;
        } else {
            wr8(missile_sprite_shift + 1 + shot, 0xFC);
            shift_down = 0xF8;
        }
        wr8(missile_height + shot, (u8)(rd8(missile_height + shot) - shift_down));
        wr8(missile_sprite_shift + shot, 0xF8);
        shift_across = 10;
        if (facing & 1) {
            flip(shot, FLIP_ACROSS);
            shift_across = (u8)-10;
        }
    } else {
        wr8(missile_sprite_shift + shot, 0xF8);
        wr8(missile_sprite_shift + 1 + shot, 0xF8);
        shift_down = (u8)-10;
        if (facing & 1) {
            flip(shot, FLIP_ACROSS | FLIP_DOWN);
            shift_down = 10;
        }
        if (kind == 1) {
            flip(shot, FLIP_ACROSS);
        }
        shift_across = 0;
    }
    shift_place(missile_y + shot, shift_down, map_wrap_height);
    shift_place(missile_x + shot, shift_across, map_wrap_width);
}

/*
 * @routine C2:C148 ObjectShotPhase
 * WHAT IT DOES: Sets the phase a shot starts with and how fast it goes.
 * HOW: 14 less the charge a frame. The start is $50 for kind 1, $30 for kind 2 and 0 for the others.
 * WAITS: no.
 * Entry: the object's record, the shot's record. Exit: nothing.
 */
void ObjectShotPhase(u16 who, u16 shot)
{
    wr8(missile_time_step + shot, (u8)(14 - rd8(actor_charge + who)));
    wr8(missile_time + shot, 0);
    u8 kind = rd8(missile_kind + shot);
    wr8(missile_arc + shot, kind == 1 ? 0x50 : kind == 2 ? 0x30 : 0);
}
