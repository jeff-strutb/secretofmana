/* object_detour.c: a follower who is stuck: looking for a way round what stands before him. */
#include "engine/party_walk.h"

#include "engine/object_walk.h"

enum { SIDE_STEP_SPEED = 3, FIELDS_TRIED = 4, FRAMES_A_FIELD = 6 };

/* The next place in a row of `count` fields that joins up with itself, forwards or back. */
static int beside(int at, bool back, int count)
{
    if (back)
        return at > 0 ? at - 1 : count - 1;
    return at + 1 >= count ? at + 1 - count : at + 1;
}

/*
 * @routine C1:B84B ObjectDetourLookCell
 * WHAT IT DOES: Tells if a field of the map is closed to the object.
 * HOW: Level 3 is closed to all, 1 and 2 to one who is on the other level. Otherwise a tile with a slanting edge counts as
 * closed too.
 */
static bool ObjectDetourLookCell(u8 plane, int column, int row)
{
    enum { WALL = 3, EDGE_KIND = 0xF0, SLANTING = 0x10 };
    const TileGround *ground = ground_of_tile(plane, map_tile_at(plane, column, row));
    u8 level = ground->flags & GROUND_PLANE;

    if (level == WALL || (level != 0 && level < WALL && (level ^ (plane & PLANE_LEVEL)) == WALL))
        return true;
    return (ground->edge & EDGE_KIND) == SLANTING;
}

/* Sends the object aside for as many frames as the fields it has to pass take. */
static void step_aside(Actor *a, s8 *speed, bool back, int fields, int more_frames)
{
    *speed = back ? -SIDE_STEP_SPEED : SIDE_STEP_SPEED;
    a->stun = (u8)(fields * FRAMES_A_FIELD + more_frames);
}

/* The other side than the last time: true is left, or up. */
static bool change_sides(Actor *a)
{
    a->detour_and_hits ^= 1;
    return a->detour_and_hits & 1;
}

/*
 * @routine C1:B78D ObjectDetourAcross
 * @routine C1:B810 ObjectDetourLookLeft
 * @routine C1:B81E ObjectDetourLookRight
 * @routine C1:B82B ObjectDetourLookColumn
 * @routine C1:B83D ObjectDetourLookBoth
 * WHAT IT DOES: For one who walks straight up or down: looks to one side for a way past, and walks there.
 * HOW: The side changes each time. The first of four fields that is free, and free before it too, decides: he goes 3 dots a
 * frame aside for 6 frames a field and 2 more. If none is, nothing happens and the other side has its turn next time.
 */
static void ObjectDetourAcross(Actor *a, int column, int row)
{
    int row_ahead = beside(row, a->speed_y < 0, g.layer_1_tiles_y);
    bool left = change_sides(a);

    for (int fields = 1; fields <= FIELDS_TRIED; fields++) {
        column = beside(column, left, g.layer_1_tiles_x);
        if (!ObjectDetourLookCell(a->plane, column, row_ahead) && !ObjectDetourLookCell(a->plane, column, row)) {
            step_aside(a, &a->speed_x, left, fields, 2);
            return;
        }
    }
}

/*
 * @routine C1:B877 ObjectDetourUpDown
 * @routine C1:B8F9 ObjectDetourLookUp
 * @routine C1:B90A ObjectDetourLookDown
 * @routine C1:B91A ObjectDetourLookRow
 * WHAT IT DOES: For one who walks straight across: looks above or below for a way past, and walks there.
 * HOW: As ObjectDetourAcross, with 6 frames a field and 8 more.
 */
static void ObjectDetourUpDown(Actor *a, int column, int row)
{
    int column_ahead = beside(column, a->speed_x < 0, g.layer_1_tiles_x);
    bool up = change_sides(a);

    for (int fields = 1; fields <= FIELDS_TRIED; fields++) {
        row = beside(row, up, g.layer_1_tiles_y);
        if (!ObjectDetourLookCell(a->plane, column_ahead, row) && !ObjectDetourLookCell(a->plane, column, row)) {
            step_aside(a, &a->speed_y, up, fields, 8);
            return;
        }
    }
}

/*
 * @routine C1:B929 ObjectDetourTurnBack
 * WHAT IT DOES: For one who walks slanting: sends him the other way up or down, for 32 frames, and starts to count anew how
 * often he is stopped.
 */
static void ObjectDetourTurnBack(Actor *a)
{
    enum { TURNED_FRAMES = 0x20 };

    a->blocked = 0;
    a->speed_y = (s8)-a->speed_y;
    a->stun = TURNED_FRAMES;
}

/*
 * @routine C1:B729 ObjectFindDetour
 * WHAT IT DOES: Makes a follower who cannot get on walk round what is in his way.
 * HOW: By his direction: straight up or down, straight across, or slanting. One who stands still is left alone.
 */
void ObjectFindDetour(Actor *a)
{
    if (a->speed_x == 0 && a->speed_y == 0)
        return;
    if (a->speed_x == 0)
        ObjectDetourAcross(a, a->x / 16, a->y / 16);
    else if (a->speed_y == 0)
        ObjectDetourUpDown(a, a->x / 16, a->y / 16);
    else
        ObjectDetourTurnBack(a);
}
