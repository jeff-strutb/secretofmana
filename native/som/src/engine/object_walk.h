/* object_walk.h: walking: the heroes, everything else on a map, and what the ground lets them do. */
#ifndef SOM_ENGINE_OBJECT_WALK_H
#define SOM_ENGINE_OBJECT_WALK_H

#include "system/state.h"

/* One frame of walking for all heroes, with the scrolling after them, and then for all other objects. */
void ObjectWalkParty(void);
bool ObjectHeldFast(const Actor *a);     /* an ailment keeps it from taking any step */

/* ---- the map under those who walk ---- */
/* The number of the tile in a field of the layer that `plane` (PLANE_SECOND) stands for, and what that tile's ground is like. */
static inline u8 map_tile_at(u8 plane, int column, int row)
{
    return plane & PLANE_SECOND ? g.map_second_fields[row][column] : g.map_fields[row][column];
}
static inline const TileGround *ground_of_tile(u8 plane, u8 tile)
{
    return plane & PLANE_SECOND ? &g.map_second_tile_grounds[tile] : &g.map_tile_grounds[tile];
}

/* A place on the map after a step, on a map of that many dots that joins up with itself. */
static inline s16 place_after(int place, int by, int map_size)
{
    int at = place + by;

    if (by < 0)
        return (s16)(at < 0 ? at + map_size : at);
    return (s16)(at >= map_size ? at - map_size : at);
}

/* ---- between the files of the walking ---- */
/* What an object is about to do. ObjectWalkTryGround may turn it aside, and fills in what lies under the new place. */
typedef struct ObjectStep {
    Actor *a;
    s16 from_x, from_y;
    s8 across, down;                    /* dots */
    u16 camera_x, camera_y;             /* scroll of the layer it is on */
    u8 width;                           /* how far it reaches */
    u8 plane;                           /* PLANE_ bits, where it comes to stand */
    u8 tile;                            /* the tile there */
    const TileGround *ground;           /* and what it is like. One that flies does not look; it keeps the ground of the one
                                           who walked before it, as in the original */
} ObjectStep;
extern const TileGround object_no_ground;       /* does nothing to anybody */

/* The object's step in this frame, with its height changed and what the ground does worked in. False: it does not move. */
bool ObjectStepBegin(ObjectStep *step, Actor *a, u8 width);
void ObjectWalkOthers(const TileGround *ground);
void ObjectRise(Actor *a);              /* its height by its speed upwards */
void ObjectWalkOnGround(ObjectStep *step);      /* what the ground and a push do to the step */
bool ObjectWalkTryGround(ObjectStep *step);     /* false: the way is blocked */
void ObjectTakePriority(const ObjectStep *step); /* the priority of its picture, from the tile it comes to */
void ObjectWalkTakeStep(const ObjectStep *step);
bool ObjectCheckStep(ObjectStep *step, bool *aside_across, bool *aside_down);   /* false: stopped. It may turn the step aside: a part
                                                   across was added to one up or down, or one down to one across */

#endif
