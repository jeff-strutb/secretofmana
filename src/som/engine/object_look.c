/* What an object looks like: its shape, its frame lists and its colours. */
#include "som.h"

enum { RECORD = 0x200, HERO_3 = 0x400, FIRST_ENEMY = 0x600 };

/*
 * @routine C0:E9F4 ObjectLoadLookFar
 * WHAT IT DOES: Door for other banks to the loading of an object's look.
 * HOW: A near call and a far return.
 * WAITS: as the loading does.
 * Entry: x the record's offset. Exit: as that routine's.
 */
struct r_a16_y16_c_v ObjectLoadLookFar(u16 x)
{
    return ObjectLoadLook(x);
}

/*
 * @routine C0:E9F8 ObjectLoadPartyLooks
 * WHAT IT DOES: Loads the looks of the three heroes.
 * HOW: One after the other, record by record.
 * WAITS: as the loading does.
 * Entry: nothing. Exit: the low byte of y as the last loading leaves it.
 */
u8 ObjectLoadPartyLooks(void)
{
    (void)ObjectLoadLook(0);
    (void)ObjectLoadLook(RECORD);
    return LO(ObjectLoadLook(2 * RECORD).y);
}

/*
 * @routine C0:EA19 ObjectLoadLook
 * WHAT IT DOES: Sets an object's look anew: the shape from its kind, then the
 * graphics or colours that go with the shape.
 * HOW: Makes the object current, forgets what it held, looks up the shape, has
 * 64 bytes (the length in $08) fetched from bank D4 at the place the shape
 * gives, and lets the object's colours be set.
 * WAITS: as the routines it calls do.
 * Entry: x the record's offset. Exit: a and y from the last call, the flags
 * from the one before.
 */
struct r_a16_y16_c_v ObjectLoadLook(u16 x)
{
    wr16(object_now, x);
    wr8(object_held_pieces + x, 0);
    wr8(object_new_frame + x, 0);
    struct r_a16_x16_v shape = ObjectSetShape(x);
    wr16(scratch_i, 0x40);
    u16 from = rd16(scratch_a);
    wr16(scratch_a, 0);
    struct r_c_v fetched = ObjectTilesUnpack(0xD4, shape.x, from);
    struct r_a16_x16_y16 coloured = EffectColoursOfWeapon();
    return (struct r_a16_y16_c_v){ coloured.a, coloured.y, fetched.c, fetched.v };
}

/*
 * @routine C0:EA3D ObjectSetShapeFar
 * WHAT IT DOES: Door for other banks to the looking up of an object's shape.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: x the record's offset. Exit: as that routine's.
 */
struct r_a16_x16_v ObjectSetShapeFar(u16 x)
{
    return ObjectSetShape(x);
}

/*
 * @routine C0:EA41 ObjectSetShape
 * WHAT IT DOES: Fills in what depends on an object's kind: its colours, its
 * shape number, its frame lists and where its tiles are.
 * HOW: The table at D0:1000 has 12 bytes a kind: the shape, a second number at
 * 3 (kept at $D030 too) and a colour number at 4, taken only if the record has
 * none yet. A second number of 4 or more, plus 18, stands for the shape from
 * here on. Four bytes at D4:C000 give a place (in units of 24 bytes, handed
 * back in $00) and the list of what is held. A hero also gets the address of
 * his own animations, 240 bytes a shape, his tile base and a frame list by the
 * shape; others have the frame list in their record, one of two by the top bit
 * of the kind.
 * WAITS: no.
 * Entry: x the record's offset. Exit: a the frame list's address (its high
 * byte is wanted), x as given, v from the last sum.
 */
struct r_a16_x16_v ObjectSetShape(u16 x)
{
    u16 kind = rd16(actor_weapon_in_hand + x) & 0xFF;
    wr16(scratch_a, (u16)(kind * 4));
    u16 row = (u16)(kind * 16);
    row -= rd16(scratch_a);

    if (rd8(object_colours + x) == 0) {
        wr8(object_colours + x, rd8(weapon_colours + row));
    }
    u8 shape = rd8(kind_look_table + row);
    wr8(object_shape + x, shape);
    u8 second = rd8(kind_look_table + 3 + row);
    wr8(object_second_shape + (x >> 3), second);
    u16 look = second < 4 ? shape : (u8)(second + 0x12);

    if (x < FIRST_ENEMY) {
        u8 own = LO(rd16(object_shape + x));
        wr16(scratch_a, (u16)(own << 8));
        u16 at = (u16)(own * 16);
        at = (u16)(rd16(scratch_a) - at);
        at += rd16(object_kind_action_list + x);
        wr16(object_action_list + x, at);
    }

    u16 place = (u16)(rd16(shape_held_table + look * 4u) << 3);
    wr16(scratch_a, place);
    u16 twice = (u16)(place << 1);
    u16 whole = (u16)(twice + rd16(scratch_a));
    bool over = (~(twice ^ place) & (twice ^ whole) & 0x8000) != 0;
    wr16(scratch_a, whole);
    wr16(object_held_list + x, rd16(shape_held_table + 2 + look * 4u));

    u16 frames;
    if (x >= FIRST_ENEMY) {
        u16 full_kind = rd16(actor_weapon_in_hand + x);
        frames = rd16(object_frame_list_first + x);
        if (full_kind & 0x8000) {
            frames = rd16(object_frame_list_second + x);
        }
    } else {
        u16 tiles = (u16)((look < 8 ? look : 0) << 8);
        if (x >= HERO_3) {
            tiles += 0x0800;
        }
        wr16(object_shift_list + x, (u16)(tiles + 0x1040));
        over = false;
        frames = rd16(shape_frame_lists + look * 2u);
    }
    wr16(object_frame_list + x, frames);
    return (struct r_a16_x16_v){ frames, x, over };
}
