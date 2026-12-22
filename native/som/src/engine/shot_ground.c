/* shot_ground.c: the ground under a missile: its height, and the tiles that a shot sets off. */
#include "engine/object_ground.h"

#include "engine/events.h"
#include "engine/missiles.h"
#include "engine/object_walk.h"

/*
 * @routine C2:C1D7 ObjectShotField
 * WHAT IT DOES: Looks up the ground under a missile, on the layer of the map it flies in.
 */
static const TileGround *ObjectShotField(const Missile *m)
{
    u8 plane = m->second_layer ? PLANE_SECOND : 0;

    return ground_of_tile(plane, map_tile_at(plane, m->x / 16, m->y / 16));
}

/*
 * @routine C2:C171 ObjectShotAddGround
 * @routine C2:C1D1 ObjectShotGroundHeight
 * WHAT IT DOES: Adds the height of the ground to the height of a new missile.
 */
void ObjectShotAddGround(Missile *m)
{
    m->height = (u8)(m->height + (ObjectShotField(m)->flags & GROUND_HEIGHT));
    m->lies_time = 0;
}

/*
 * @routine C2:C183 ObjectShotOverGround
 * WHAT IT DOES: Tells how high the ground under a flying missile is, and lets it set off a tile that waits for one.
 * HOW: Only missiles of a hero whom a player leads do that, while no event runs; the missile is gone then. For the kinds that come back
 * the ground counts as flat.
 */
int ObjectShotOverGround(Actor *owner, Missile *m)
{
    enum { EDGE_KIND = 0xF0, STARTS_EVENT = 0xF0 };
    const TileGround *ground = ObjectShotField(m);

    if (owner->player != 0 && g.event_state == EVENT_NONE && (ground->edge & EDGE_KIND) == STARTS_EVENT) {
        g.led_hero = owner;
        EventStart((u16)(ground->other << 4 | (ground->edge & 0x0F)));
        m->kind = 0;
        return -1;
    }
    return m->kind < MISSILE_COMES_BACK ? ground->flags & GROUND_HEIGHT : 0;
}
