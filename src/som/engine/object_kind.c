/* What an object takes from the map and from its kind: the ground under it, values, colours. */
#include "som.h"

enum { RECORD = 0x200, FIRST_ENEMY = 0x600, SECOND_PLANE = 0x80 };

/*
 * @routine C1:DF22 ObjectLookUpGroundFar
 * WHAT IT DOES: Door for other banks to looking up the ground under an object.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: x the record. Exit: a, only the high byte of which counts: $00B of the record.
 */
u16 ObjectLookUpGroundFar(u16 x)
{
    return ObjectLookUpGround(x);
}

/*
 * @routine C1:DF26 ObjectLookUpGroundParty
 * WHAT IT DOES: Looks up the ground under the three heroes.
 * HOW: One after the other.
 * WAITS: no.
 * Entry: nothing. Exit: a, only the high byte of which counts: $00B of the third hero's record.
 */
u16 ObjectLookUpGroundParty(void)
{
    (void)ObjectLookUpGround(0);
    (void)ObjectLookUpGround(RECORD);
    return ObjectLookUpGround(2 * RECORD);
}

/*
 * @routine C1:DF37 ObjectLookUpGround
 * WHAT IT DOES: Looks up the field of the map on which an object stands, and what follows from it.
 * HOW: The field comes out of the map of the object's plane, 128 to a line, at $7F0000 or $7F4000, and its
 * first word out of the four bytes for each kind of field at $7FB800 or $7FBC00. The low two bits are
 * added to $00B of the record, three bits of the high byte go to $08E, the priority of its picture, and
 * the field's number to $04C.
 * WAITS: no.
 * Entry: x the record. Exit: a, only the high byte of which counts: $00B of the record.
 */
u16 ObjectLookUpGround(u16 x)
{
    wr16(scratch_a, rd16(object_x + x) >> 4);
    u16 place = (u16)((rd16(object_y + x) & 0x0FF0) << 3);
    place |= rd16(scratch_a);
    wr8(scratch_g, 0x7F);
    wr8(scratch_i + 1, 0x7F);
    if (rd8(object_plane + x) & SECOND_PLANE) {
        wr16(scratch_e, 0x4000);
        wr16(scratch_h, 0xBC00);
    } else {
        wr16(scratch_e, 0x0000);
        wr16(scratch_h, 0xB800);
    }
    u16 field = rd16(rd24(scratch_e) + place);
    wr16(scratch_a, field);
    u16 values = rd16(rd24(scratch_h) + (field & 0xFF) * 4u);
    u8 plane = LO(values) & 3;
    plane |= rd8(object_plane + x);
    wr8(object_plane + x, plane);
    wr8(object_priority + x, HI(values) & 7);
    u8 number = rd8(scratch_a);
    wr8(object_tile + x, number);
    return W(plane, number);
}

/*
 * @routine C1:DFCF ObjectCopyKindValuesFar
 * WHAT IT DOES: Door for other banks to loading the values of an object's kind.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: x the record. Exit: nothing.
 */
void ObjectCopyKindValuesFar(u16 x)
{
    ObjectCopyKindValues(x);
}

/*
 * @routine C1:DFD3 ObjectCopyKindValues
 * WHAT IT DOES: Copies the values of an object's kind into its record.
 * HOW: 16 bytes for each kind from D0:0000 on go to $070 to $07F. One of the words goes on to $065. The
 * first word is where the body's picture lies: its low ten bits times 64 the address ($080), the three
 * bits above them the bank from $D5 on ($082).
 * WAITS: no.
 * Entry: x the record, $180 of it the kind. Exit: nothing.
 */
void ObjectCopyKindValues(u16 x)
{
    wr16(scratch_a, 8);
    u16 from = (u16)((rd16(object_body_kind + x) & 0xFF) << 4);
    u16 to = x;
    do {
        wr16(object_body_picture + to, rd16(object_kinds + from));
        from = (u16)(from + 2);
        to = (u16)(to + 2);
    } while (dec16(scratch_a) != 0);
    wr16(object_action_list + x, rd16(object_kind_action_list + x));
    wr16(object_body_source + x, (u16)((rd16(object_body_picture + x) & 0x03FF) << 6));
    wr8(object_body_tile_bank + x, (u8)(((rd8(object_body_traits + x) >> 2) & 7) + 0xD5));
}

/*
 * @routine C1:E01E ObjectLoadColoursFar
 * WHAT IT DOES: Door for other banks to loading an object's colours.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: x the record. Exit: nothing.
 */
void ObjectLoadColoursFar(u16 x)
{
    (void)ObjectLoadColours(x, false);
}

/*
 * @routine C1:E022 ObjectLoadColours
 * WHAT IT DOES: Loads the 15 colours of an object, those shown and the plain ones that are kept.
 * HOW: The set of colours has the number of the kind, and its colours stop moving. A hero with bit 5 of
 * $191 set, one of his conditions, has a set of his own instead, 231 and on. The sets have 30 bytes each
 * from C8:1000 on.
 * WAITS: no.
 * Entry: x the record, v handed through. Exit: v clear for the hero's other set, else as it was.
 */
bool ObjectLoadColours(u16 x, bool v)
{
    enum { OTHER_COLOURS = 0x20, FIRST_OTHER_SET = 231, COLOURS = 15 };

    u8 set;
    if (x < FIRST_ENEMY && (rd8(actor_condition_now + 1 + x) & OTHER_COLOURS)) {
        set = (u8)((HI(x) >> 1) + FIRST_OTHER_SET);
        v = false;
    } else {
        set = rd8(object_body_kind + x);
        wr8(palette_cycle_flags + x, 0);
    }
    wr8(WRMPYA, set);
    wr8(WRMPYB, 2 * COLOURS);
    u16 to = rd16(object_colours_at + x);
    wr16(scratch_a, COLOURS);
    u16 from = rd16(RDMPYL);
    do {
        u16 colour = rd16(object_colour_sets + from);
        wr16(sprite_palettes + to, colour);
        wr16(sprite_palettes_plain + to, colour);
        to = (u16)(to + 2);
        from = (u16)(from + 2);
    } while (dec16(scratch_a) != 0);
    return v;
}
