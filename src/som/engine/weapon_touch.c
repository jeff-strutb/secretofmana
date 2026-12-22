/* What a weapon touches: the map's fields that it changes, and the boxes of two objects. */
#include "som.h"

enum { TURNED = 0x80, SECOND_PLANE = 0x80 };

/*
 * @routine C1:D285 ObjectAskSound
 * WHAT IT DOES: Asks for the sound of something an object did, heard from the side it stands on.
 * HOW: The number goes to $95 and the side is worked out from the object's place on the screen. An
 * asked number of $80 and more is not replaced.
 * WAITS: no.
 * Entry: a the number of the sound, x the object's record. Exit: nothing.
 */
void ObjectAskSound(u8 sound, u16 x)
{
    if (rd8(object_sound) & 0x80) {
        return;
    }
    wr8(object_sound, sound);
    (void)ObjectSoundSideOwn(x);
}

/*
 * @routine C1:D28F ObjectAskSoundFar
 * WHAT IT DOES: Door for other banks to asking for an object's sound.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: a the number of the sound, x the object's record. Exit: nothing.
 */
void ObjectAskSoundFar(u8 sound, u16 x)
{
    ObjectAskSound(sound, x);
}

/* A place on the map plus a signed distance, brought back onto a map that joins up with itself. */
static u16 beside(u32 distance, u32 place, u32 size)
{
    u8 way = rd8(distance);
    if (!(way & 0x80)) {
        u16 at = (u16)(way + rd16(place));
        if (at >= rd16(size)) {
            at = (u16)(at - rd16(size));
        }
        return at;
    }
    u16 at = (u16)((0xFF00 | way) + rd16(place));
    if (at & 0x8000) {
        at = (u16)(at + rd16(size));
    }
    return at;
}

/* Whether a weapon of the object's shape changes a field: kinds 0 to 7 want that very shape, kinds 8 to
   11 one out of a group. */
static bool shape_fits(u8 kind, u16 x)
{
    if (kind > 11) {
        return false;
    }
    u8 shape = rd8(object_shape + x);
    switch (kind) {
    case 8:
        return shape == 1 || shape == 2;
    case 9:
        return shape == 3 || shape == 4;
    case 10:
        return shape >= 5;
    case 11:
        return shape < 3;
    default:
        return shape == kind;
    }
}

/*
 * @routine C1:D293 MapStrikeField
 * WHAT IT DOES: Looks at the field of the map a hero's weapon reaches. A field that this weapon can
 * change becomes another one, and a field with a door's number behind it asks for that door.
 * HOW: The middle of the weapon's box ($0C0 of the record) is moved by 8 dots to one of its corners, the
 * low four bits of $56 saying which; with 3 nothing is looked at. That place gives the field, 128 to a
 * line, in the map of the object's plane at $7F0000 or $7F4000. Each kind of field has four bytes at
 * $7FB800 or $7FBC00. Of the second word the low byte is what a weapon does there: $C0 to $CB the field
 * changes into the one in the high byte, if the weapon's shape fits; $F0 to $FF with the high byte make a
 * number of 12 bits, which goes to $0E with bit 15 set, if a player leads the hero and none is there
 * yet. For a changed field $82 keeps the plane (1 or $80) and $83 the line on the screen, so that it is
 * drawn again, and there is a sound, except for the field $C1. Otherwise $82 is cleared.
 * WAITS: no.
 * Entry: x the hero's record. Exit: nothing.
 */
void MapStrikeField(u16 x)
{
    enum { SILENT_FIELD = 0xC1, FIRST_SOUND = 0xD8 };

    wr16(scratch_e, rd16(object_held_box + x));
    wr16(scratch_g, 0x1010);
    u16 corner = rd16(frame_turn) & 0x0F;
    if (corner == 3) {
        return;
    }
    u16 size = rd16(scratch_g);
    u8 across = LO(size) >> 1;
    u8 down = HI(size) >> 1;
    if (corner == 0 || corner == 2) {
        across = (u8)-across;
    }
    if (corner == 0 || corner == 1) {
        down = (u8)-down;
    }
    wr8(scratch_f, (u8)(down + rd8(scratch_f)));
    wr8(scratch_e, (u8)(across + rd8(scratch_e)));

    /* the map and the kinds of fields of the object's plane */
    wr8(scratch_c, 0x7F);
    wr8(scratch_i, 0x7F);
    wr8(changed_field_layer, 1);
    u8 plane = rd8(object_plane + x);
    u16 map = 0;
    wr16(scratch_g, 0xB800);
    if (plane & SECOND_PLANE) {
        wr8(changed_field_layer, SECOND_PLANE);
        wr16(scratch_g, 0xBC00);
        map = 0x4000;
    }
    wr16(scratch_a, map);

    wr16(scratch_k, beside(scratch_e, object_x + x, map_wrap_width) >> 4);
    u16 line = beside(scratch_f, object_y + x, map_wrap_height);
    wr16(scratch_e, line);
    u16 field = (u16)((line & 0x0FF0) << 3) | rd16(scratch_k);
    field = (u16)(field + rd16(scratch_a));
    wr16(scratch_a, field);
    u16 number = rd16(rd24(scratch_a)) & 0xFF;
    u16 what = rd16(rd24(scratch_g) + number * 4u + 2u);
    wr8(scratch_k, LO(what));

    if ((what & 0xF0) == 0xF0) {
        if (rd8(object_player + x) != 0) {
            u8 asked = rd8(scratch_o);
            asked |= rd8(scratch_p);
            if (asked == 0) {
                u8 low = (u8)(rd8(scratch_k) << 4);
                wr16(scratch_o, (u16)(W(HI(what), low) >> 4) | 0x8000);
                wr16(work_m, x);
                wr16(work_o, 0);
            }
        }
    } else if ((what & 0xF0) == 0xC0 && shape_fits(rd8(scratch_k) & 0x0F, x)) {
        u8 changed = HI(what);
        wr8(rd24(scratch_a), changed);

        plane = rd8(changed_field_layer);
        line = rd16(scratch_e);
        u16 top = rd16(plane & SECOND_PLANE ? map_second_scroll_y : map_scroll_y);
        bool below = line >= top;
        line = (u16)(line - top);
        if (!below) {
            line = (u16)(line + rd16(second_wrap_or_hover_drift));
        }
        wr8(changed_field_line, LO(line));
        if (changed != SILENT_FIELD) {
            ObjectAskSound((u8)((rd8(scratch_k) & 0x0F) + FIRST_SOUND), x);
        }
        return;
    }
    wr8(changed_field_layer, 0);
}

/* Whether two boxes are too far apart in one direction to touch. */
static bool apart(u32 way, u32 one, u32 other, u32 distance, u32 reach)
{
    u8 between;
    if (rd8(way) & TURNED) {
        u8 from = rd8(other);
        between = (u8)(rd8(one) - from);
    } else {
        u8 from = rd8(one);
        between = (u8)(rd8(other) - from);
    }
    u8 off = (u8)(between + rd8(distance));
    if ((between & 0x80) && (off & 0x80)) {
        off = (u8)-off;
    }
    return off >= rd8(reach);
}

/*
 * @routine C1:D42A ObjectBoxesApart
 * WHAT IT DOES: Whether a box of one object and a box of another do not touch.
 * HOW: Half the sum of the two sizes is the reach, left in $12 and $13. Across and then down, the
 * distance of the two middles, turned round by bit 7 of $06 or $07, is added to the distance of the two
 * objects and compared with the reach. All of it in single bytes.
 * WAITS: no.
 * Entry: $10 and $11 the middle of the one box, across and down, $12 and $13 its size, $14 to $17 the
 * same of the other box, $0A and $0B the distance of the objects. Exit: true if they are apart.
 */
bool ObjectBoxesApart(void)
{
    u8 size = rd8(work_c);
    wr8(work_c, (u8)(size + rd8(work_g)) >> 1);
    size = rd8(work_d);
    wr8(work_d, (u8)(size + rd8(work_h)) >> 1);
    if (apart(scratch_g, work_a, object_now, scratch_k, work_c)) {
        return true;
    }
    return apart(scratch_h, work_b, work_f, scratch_k + 1, work_d);
}
