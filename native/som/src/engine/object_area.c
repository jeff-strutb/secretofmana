/* object_area.c: the part of the map in which waiting objects come into play. */
#include "engine/object_ground.h"

#include "engine/objects.h"

/* A stretch along one direction, in tiles: where it begins, counted from the picture's corner, and how long it is. */
typedef struct Stretch {
    s8 first;
    u8 size;
} Stretch;

/* The tile an edge of the area lies on, on a layer of `map_tiles` that joins up with itself. */
static u8 edge_tile(u16 scroll, s8 offset, u8 map_tiles)
{
    int tile = scroll / 16 + offset;

    if (offset < 0) {
        return (u8)(tile < 0 ? tile + map_tiles : tile);
    }
    return (u8)(tile >= map_tiles ? tile - map_tiles : tile);
}

/*
 * @routine C0:E111 ObjectAreaAroundPicture
 * WHAT IT DOES: Works out an area of the map from its place to the picture, for both layers.
 */
static MapArea ObjectAreaAroundPicture(Stretch across, Stretch down)
{
    return (MapArea){
        .whole_map = false,
        .first_x = edge_tile(g.map_scroll_x, across.first, g.layer_1_tiles_x),
        .first_y = edge_tile(g.map_scroll_y, down.first, g.layer_1_tiles_y),
        .second_x = edge_tile(g.map_second_scroll_x, across.first, g.layer_2_tiles_x),
        .second_y = edge_tile(g.map_second_scroll_y, down.first, g.layer_2_tiles_y),
        .width = across.size,
        .height = down.size
    };
}

/*
 * @routine C0:E058 ObjectAreaAhead
 * WHAT IT DOES: Chooses the strip outside the picture in which objects are looked for, on the side the party walks to.
 * HOW: By the way the hero goes whom the others follow: a strip along one side, or a corner when he walks at a slant. While he stands
 * the four sides take turns, each for four frames.
 */
MapArea ObjectAreaAhead(void)
{
    enum { TO_LEFT, TO_RIGHT, UPWARDS, DOWNWARDS, UP_LEFT, UP_RIGHT, DOWN_LEFT, DOWN_RIGHT };
    static const struct { Stretch across, down; } strips[] = {
        [TO_LEFT] = { { -8, 6 }, { -2, 18 } },
        [TO_RIGHT] = { { 18, 6 }, { -2, 18 } },
        [UPWARDS] = { { -2, 20 }, { -8, 6 } },
        [DOWNWARDS] = { { -2, 20 }, { 18, 6 } },
        [UP_LEFT] = { { -8, 6 }, { -8, 16 } },
        [UP_RIGHT] = { { 18, 6 }, { -8, 16 } },
        [DOWN_LEFT] = { { -8, 6 }, { 8, 16 } },
        [DOWN_RIGHT] = { { 18, 6 }, { 8, 16 } }
    };
    const Actor *leader = g.leader_record != NULL ? g.leader_record : &g.actors[BOY];   /* the boy before anybody has led */
    int side;

    if (leader->speed_y == 0) {
        side = leader->speed_x == 0 ? g.frame_counter / 4 % 4 : leader->speed_x < 0 ? TO_LEFT : TO_RIGHT;
    } else if (leader->speed_y < 0) {
        side = leader->speed_x == 0 ? UPWARDS : leader->speed_x < 0 ? UP_LEFT : UP_RIGHT;
    } else {
        side = leader->speed_x == 0 ? DOWNWARDS : leader->speed_x < 0 ? DOWN_LEFT : DOWN_RIGHT;
    }
    return ObjectAreaAroundPicture(strips[side].across, strips[side].down);
}

/*
 * @routine C0:E0EB ObjectAreaAtStart
 * WHAT IT DOES: Chooses the area in which objects are there from the start when a map is entered: all of it when every object can have
 * a record, else the picture and 8 tiles around it.
 */
MapArea ObjectAreaAtStart(void)
{
    static const Stretch around = { -8, 32 };
    int records = g.map_has_fights ? ENEMIES : ACTORS - HEROES;

    if (g.place_count <= records) {
        return (MapArea){ .whole_map = true };
    }
    return ObjectAreaAroundPicture(around, around);
}
