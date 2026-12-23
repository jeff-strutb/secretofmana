/* missile_draw.c: thrown and shot weapons on the screen. */
#include "engine/missiles.h"

#include "plus/plus.h"

/*
 * @routine C2:C4C9 WeaponMissileOnScreen
 * WHAT IT DOES: Works out where on the screen a missile is.
 */
ScreenSpot WeaponMissileOnScreen(const Missile *m)
{
    u16 scroll_x = m->second_layer ? g.map_second_scroll_x : g.map_scroll_x;
    u16 scroll_y = m->second_layer ? g.map_second_scroll_y : g.map_scroll_y;

    return (ScreenSpot){
        place_seen_across((u16)m->x, m->second_layer, scroll_x),
        place_seen_down((u16)m->y, m->second_layer, scroll_y)
    };
}

/*
 * @routine C2:C485 WeaponMissileSpin
 * WHAT IT DOES: Gives a spinning missile its picture for this moment.
 * HOW: Four pictures in 16 frames out of two tiles: the first, the second upside down, the first turned over across, the second.
 */
static void WeaponMissileSpin(Piece *piece, int kind)
{
    int moment = g.frame_counter >> 2 & 3;

    piece->tile &= 0xFC;
    piece->look &= (u8)~(TURNED_ACROSS | TURNED_DOWN);
    if (moment & 1)
        piece->tile += 2;
    if (plus(PLUS_POLISHED_WEAPONS)) {          /* half a turn between the first two and the others; what is round is not turned */
        if ((moment == 1 || moment == 2) && kind == MISSILE_COMES_BACK)
            piece->look |= TURNED_ACROSS | TURNED_DOWN;
        return;
    }
    if (moment == 1)
        piece->look |= TURNED_DOWN;
    if (moment == 2)
        piece->look |= TURNED_ACROSS;
}

/* The long kind is of two pieces: the second lies 16 dots behind the first, turned over. */
static void draw_long(const Missile *m, ScreenSpot at)
{
    Piece pieces[2] = { m->piece, m->piece };

    switch (m->way) {
    case WAY_UP:
        pieces[1].y += 16;
        break;
    case WAY_DOWN:
        pieces[1].y -= 16;
        break;
    case WAY_RIGHT:
        pieces[1].x += 16;
        break;
    case WAY_LEFT:
        pieces[1].x -= 16;
        break;
    }
    pieces[1].look ^= m->way == WAY_RIGHT || m->way == WAY_LEFT ? TURNED_ACROSS : TURNED_DOWN;
    SpritePutPieces(pieces, 2, at.x, at.y);
}

/*
 * @routine C2:C3E5 WeaponMissileDraw
 * WHAT IT DOES: Draws one missile that is in the air or lies on the ground. Those that come back spin while they fly.
 */
static void WeaponMissileDraw(Missile *m)
{
    if (m->kind == 0 || m->wait != 0)
        return;
    if (m->kind == MISSILE_LONG) {
        draw_long(m, WeaponMissileOnScreen(m));
        return;
    }
    if (m->kind >= MISSILE_COMES_BACK && m->lies_time == 0 && (g.frame_counter & 3) == 0)
        WeaponMissileSpin(&m->piece, m->kind);
    ScreenSpot at = WeaponMissileOnScreen(m);
    SpritePutPieces(&m->piece, 1, at.x, at.y);
}

/*
 * @routine C2:C3C1 WeaponMissilesDraw
 * WHAT IT DOES: Draws the three missiles of an object.
 */
void WeaponMissilesDraw(Actor *owner)
{
    for (int i = 0; i < ACTOR_MISSILES; i++)
        WeaponMissileDraw(&owner->missiles[i]);
}
