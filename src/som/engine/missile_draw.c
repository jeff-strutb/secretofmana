/* Putting thrown and shot weapons on the screen. */
#include "som.h"

enum { MISSILE = 0x10, NOT_STARTED = 0xF8, TWO_PIECES = 2, OTHER_PLANE = 0x80 };
/* The top bits of a sprite's attributes: turned over across and upside down. */
enum { MIRRORED = 0x40, UPSIDE_DOWN = 0x80 };

/*
 * @routine C2:C3C1 WeaponMissilesDraw
 * WHAT IT DOES: Draws the three missiles of an object.
 * HOW: Their records lie 16 bytes apart at an eighth of the object's offset.
 * WAITS: no.
 * Entry: the object's record. Exit: nothing.
 */
void WeaponMissilesDraw(u16 owner)
{
    u16 missile = owner >> 3;

    for (int i = 0; i < 3; i++) {
        WeaponMissileDraw(missile);
        missile = (u16)(missile + MISSILE);
    }
}

/*
 * @routine C2:C3E5 WeaponMissileDraw
 * WHAT IT DOES: Draws one missile that is in the air or lies on the ground.
 * HOW: Kind 2 is of two pieces: its sprite is copied twice to $38 of the owner's 64 bytes, the second 16
 * dots below, above, right or left of the first for the ways up, down, right and left, and turned over.
 * Every other kind is one sprite, at $0C of its record; kinds from 3 on turn to their next picture every
 * fourth frame while they fly.
 * WAITS: no.
 * Entry: the missile. Exit: nothing.
 */
void WeaponMissileDraw(u16 missile)
{
    u8 kind = rd8(missile_kind + missile);
    if (kind == 0 || (kind & NOT_STARTED)) {
        return;
    }

    if (kind != TWO_PIECES) {
        u8 lies = rd8(missile_lies_time + missile);
        if (lies == 0 && kind > TWO_PIECES && (rd8(frame_counter) & 3) == 0) {
            WeaponMissileSpin(missile);
        }
        (void)WeaponMissileOnScreen(missile);
        wr16(scratch_c, 1);
        SpritePutPiecesFar((u16)(missile + 0x000C) | 0xD000);
        return;
    }

    (void)WeaponMissileOnScreen(missile);
    wr16(scratch_c, 2);
    u16 pieces = (missile & 0x03C0) | 0xD038;
    u16 offset = rd16(missile_sprite_shift + missile);
    wr16(scratch_a + pieces, offset);
    wr16(scratch_e + pieces, offset);
    u16 tile = rd16(missile_tile + missile);
    wr16(scratch_c + pieces, tile);
    wr16(scratch_g + pieces, tile);

    u8 way = rd8(missile_way + missile) & 3;
    bool across = way >= 2;
    bool towards_smaller = (way & 1) != 0;
    u32 second = (across ? scratch_e : scratch_f) + pieces;
    u8 place = rd8(second);
    wr8(second, (u8)(towards_smaller ? place - 16 : place + 16));
    u32 look = scratch_h + pieces;
    wr8(look, rd8(look) ^ (across ? MIRRORED : UPSIDE_DOWN));
    SpritePutPiecesFar(pieces);
}

/*
 * @routine C2:C485 WeaponMissileSpin
 * WHAT IT DOES: Gives a spinning missile its picture for this moment.
 * HOW: Four pictures in 16 frames out of two tiles: the first, the second upside down, the first turned
 * over across, the second.
 * WAITS: no.
 * Entry: the missile. Exit: nothing.
 */
void WeaponMissileSpin(u16 missile)
{
    enum { KEPT = 0x3FFC, SECOND_TILE = 2 };

    u16 tile = rd16(missile_tile + missile) & KEPT;
    switch (rd8(frame_counter) >> 2 & 3) {
    case 0:
        break;
    case 1:
        tile = (tile | UPSIDE_DOWN << 8) + SECOND_TILE;
        break;
    case 2:
        tile |= MIRRORED << 8;
        break;
    default:
        tile += SECOND_TILE;
        break;
    }
    wr16(missile_tile + missile, tile);
}

/* A place on the map less the view's; one that lies behind the view's edge is tried once round the map, and
   taken when that is near enough to be seen. */
static u16 on_screen(u32 place, u32 view, u32 size, u16 near, u32 to)
{
    u16 at = rd16(place);
    u16 from = rd16(view);
    bool behind = at < from;
    at = (u16)(at - from);
    wr16(to, at);
    if (behind) {
        at = (u16)(at + rd16(size));
        if (at < near) {
            wr16(to, at);
        }
    }
    return at;
}

/*
 * @routine C2:C4C9 WeaponMissileOnScreen
 * WHAT IT DOES: Works out where on the screen a missile is.
 * HOW: Its place on the map less that of the view, for the plane it flies in. The results go to $0004
 * across and $0006 down.
 * WAITS: no.
 * Entry: the missile. Exit: the last sum; its high byte is handed on by the callers.
 */
u16 WeaponMissileOnScreen(u16 missile)
{
    enum { NEAR_ACROSS = 0x180, NEAR_DOWN = 0x140 };

    if (rd8(missile_way + missile) & OTHER_PLANE) {
        (void)on_screen(missile_x + missile, map_second_scroll_x, map_wrap_width, NEAR_ACROSS, scratch_e);
        return on_screen(missile_y + missile, map_second_scroll_y, map_wrap_height, NEAR_DOWN, scratch_g);
    }
    (void)on_screen(missile_x + missile, map_scroll_x, map_wrap_width, NEAR_ACROSS, scratch_e);
    return on_screen(missile_y + missile, map_scroll_y, map_wrap_height, NEAR_DOWN, scratch_g);
}
