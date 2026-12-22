/* object_shots.c: weapons that are thrown or shot leave the hand. */
#include "engine/missiles.h"

#include "engine/object_ground.h"
#include "engine/object_tiles.h"
#include "engine/object_walk.h"
#include "engine/objects.h"

enum { FIRST_SHOT_PIECE = 8, SHOT_TILES = 8, NO_TILE = 0xFF };

static void turn_over(Missile *m, u8 ways)
{
    m->piece.look ^= ways;
}

/* A missile thrown to the side starts 10 dots in front, and as much lower as its picture is higher. */
static void place_to_side(Missile *m)
{
    s8 down = m->kind == MISSILE_STRAIGHT ? 0 : m->kind == MISSILE_LONG ? -16 : -8;
    int across = 10;

    m->piece.x = -8;
    m->piece.y = m->kind == MISSILE_STRAIGHT ? -8 : m->kind == MISSILE_LONG ? -12 : -4;
    m->height = (u8)(m->height - down);
    if (m->way == WAY_LEFT) {
        turn_over(m, TURNED_ACROSS);
        across = -10;
    }
    m->y = place_after(m->y, down, g.map_wrap_height);
    m->x = place_after(m->x, across, g.map_wrap_width);
}

static void place_up_or_down(Missile *m)
{
    int down = -10;

    m->piece.x = -8;
    m->piece.y = -8;
    if (m->way == WAY_DOWN) {
        turn_over(m, TURNED_ACROSS | TURNED_DOWN);
        down = 10;
    }
    if (m->kind == MISSILE_STRAIGHT)
        turn_over(m, TURNED_ACROSS);
    m->y = place_after(m->y, down, g.map_wrap_height);
}

/*
 * @routine C2:C04D ObjectShotPlace
 * WHAT IT DOES: Sets a missile where it leaves the object, turned the right way.
 * HOW: Its tiles lie 32 behind those of what the object holds, and its priority is the body's. Its place down has its height taken off,
 * as it is seen that much higher. The pictures are drawn for one way and turned over for the other.
 */
static void ObjectShotPlace(const Actor *a, Missile *m)
{
    u16 look = (u16)(((a->body_list_made[0].look & 0x30) << 8 | a->held_tile) + FIRST_SHOT_PIECE * 4);
    int height = a->height + a->lift;

    m->piece.tile = (u8)look;
    m->piece.look = (u8)(look >> 8);
    m->height = (u8)height;
    m->x = a->x;
    m->y = place_after(a->y, -height, g.map_wrap_height);
    if (m->way == WAY_RIGHT || m->way == WAY_LEFT)
        place_to_side(m);
    else
        place_up_or_down(m);
}

/*
 * @routine C2:C148 ObjectShotPhase
 * WHAT IT DOES: Sets how fast a missile goes through its flight, slower with a charge, and where on its arc it starts.
 */
static void ObjectShotPhase(const Actor *a, Missile *m)
{
    m->time_step = 14 - a->charge;
    m->time = 0;
    m->arc = m->kind == MISSILE_STRAIGHT ? 0x50 : m->kind == MISSILE_LONG ? 0x30 : 0;
}

/*
 * @routine C2:C021 ObjectShotMake
 * WHAT IT DOES: Makes a missile, which flies the way the object faces.
 */
static void ObjectShotMake(const Actor *a, Missile *m)
{
    m->kind = a->shot_shape;
    m->wait = 0;
    m->way = a->facing & FACES_LEFT ? WAY_LEFT : a->facing;
    m->second_layer = (a->plane & PLANE_SECOND) != 0;
    ObjectShotPlace(a, m);
    ObjectShotAddGround(m);
    ObjectShotPhase(a, m);
}

/*
 * @routine C2:C000 ObjectShotCopy
 * WHAT IT DOES: Copies all but the kind of an object's first missile to the other two.
 */
static void ObjectShotCopy(Missile missiles[ACTOR_MISSILES])
{
    for (int i = 1; i < ACTOR_MISSILES; i++) {
        u8 kind = missiles[i].kind;
        u8 wait = missiles[i].wait;
        missiles[i] = missiles[0];
        missiles[i].kind = kind;
        missiles[i].wait = wait;
    }
}

/*
 * @routine C2:BF83 ObjectShotTiles
 * WHAT IT DOES: Puts the picture of the missile into the list of tiles that are sent for what the object holds, as its last two pieces.
 * HOW: The first two kinds have one picture for up and down and one for the sides.
 */
static void ObjectShotTiles(Actor *a)
{
    bool to_side = a->facing >= FACING_RIGHT;
    int shape;

    if (a->shot_shape == MISSILE_STRAIGHT)
        shape = to_side ? 0 : 1;
    else if (a->shot_shape == MISSILE_LONG)
        shape = to_side ? 2 : 3;
    else
        shape = a->shot_shape == 3 ? 4 : a->shot_shape == 4 ? 5 : 6;

    for (int i = 0; i < SHOT_TILES; i++) {
        u8 tile = data.shot_shapes[shape * SHOT_TILES + i];
        a->held_tiles[FIRST_SHOT_PIECE * 4 + i] = tile == NO_TILE ? NULL : ObjectTile(a, tile);
    }
}

/*
 * @routine C2:BF1D ObjectShoot
 * WHAT IT DOES: Lets an object's missiles fly, if its weapon has any and none is under way.
 * HOW: With a charge of 3 or more a second one starts 10 frames later, with 6 or more a third one 20 frames later. The long ones go faster
 * by 2 each. A slip of the original: the kinds of the second and the third are not cleared, so one that was still in the air when a spell
 * broke the last attack off flies again with this one.
 */
void ObjectShoot(Actor *a)
{
    Missile *m = a->missiles;

    if (a->missiles_fly || a->shot_shape == 0)
        return;
    a->detour_and_hits = 0;
    a->missiles_fly = true;
    ObjectShotMake(a, &m[0]);
    ObjectShotCopy(m);

    if (a->charge >= 3) {
        m[1].kind = m[0].kind;
        m[1].wait = 10;
        if (a->charge >= 6) {
            m[2].kind = m[0].kind;
            m[2].wait = 20;
        }
        if (m[0].kind == MISSILE_LONG) {
            m[1].time_step += 2;
            m[2].time_step += 4;
        }
    }
    a->held_last_block = true;
    ObjectShotTiles(a);
}
