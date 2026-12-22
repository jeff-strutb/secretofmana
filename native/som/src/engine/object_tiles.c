/* object_tiles.c: the tiles of what the foremost objects hold and of the effects they are under. */
#include "engine/object_tiles.h"

enum { ROOMS = HEROES + ENEMIES, TILE = 32, ROWS = 8 };

/* The rooms, each for one of the three heroes or the three enemies of a map with fights. */
static KEEP u8 rooms[ROOMS][ROOM_TILES][TILE];

/* One row of a packed tile, a bit for each of its eight dots in every plane. */
typedef struct Row { u8 lower, middle, upper; } Row;

/*
 * @routine C1:C5D1 ObjectTilesColoursFirst
 * WHAT IT DOES: Colours 0 to 5 stay as they are, 6 and 7 become 0.
 */
static void ObjectTilesColoursFirst(Row row, u8 planes[4])
{
    u8 kept = (u8)~(row.middle & row.upper);

    planes[0] = row.lower & kept;
    planes[1] = row.middle & kept;
    planes[2] = row.upper & kept;
    planes[3] = 0;
}

/*
 * @routine C1:C731 ObjectTilesColoursSecond
 * WHAT IT DOES: Colours 1 to 6 become 6 to 11, 7 becomes 0 and 0 becomes 1.
 */
static void ObjectTilesColoursSecond(Row row, u8 planes[4])
{
    planes[0] = (u8)~row.lower;
    planes[1] = row.lower ^ row.middle;
    planes[2] = (u8)~row.upper & planes[1];
    planes[3] = (row.lower & row.middle) ^ row.upper;
}

/*
 * @routine C1:C8A9 ObjectTilesColoursThird
 * WHAT IT DOES: Colours 0 to 5 become 10 to 15, 6 and 7 become 0.
 */
static void ObjectTilesColoursThird(Row row, u8 planes[4])
{
    planes[3] = (u8)~(row.middle & row.upper);
    planes[0] = row.lower & planes[3];
    planes[1] = (u8)~row.middle;
    planes[2] = row.middle ^ row.upper;
}

/*
 * @routine C1:C583 ObjectTilesUnpackBySet
 * WHAT IT DOES: Unpacks tiles of three planes into tiles of four, with one of three sets of colours.
 */
void ObjectTilesUnpackBySet(TileColours colours, const u8 *packed, u8 *to, int count)
{
    for (int tile = 0; tile < count; tile++, packed += PACKED_TILE, to += TILE) {
        for (int i = 0; i < ROWS; i++) {
            Row row = { packed[3 * i], packed[3 * i + 1], packed[3 * i + 2] };
            u8 planes[4];

            if (colours == COLOURS_0_TO_5)
                ObjectTilesColoursFirst(row, planes);
            else if (colours == COLOURS_6_TO_11)
                ObjectTilesColoursSecond(row, planes);
            else
                ObjectTilesColoursThird(row, planes);
            to[2 * i] = planes[0];
            to[2 * i + 1] = planes[1];
            to[2 * i + 16] = planes[2];
            to[2 * i + 17] = planes[3];
        }
    }
}

/*
 * @routine C1:C599 ObjectTilesUnpack
 * WHAT IT DOES: Unpacks the tiles of an object into its room. The first of the three objects of a side gets the first colours, and so on.
 */
void ObjectTilesUnpack(const Actor *a, int first, const u8 *packed, int count)
{
    static const TileColours colours[3] = { COLOURS_0_TO_5, COLOURS_6_TO_11, COLOURS_10_TO_15 };
    int number = actor_number(a);

    ObjectTilesUnpackBySet(colours[number % 3], packed, rooms[number][first], count);
}

TileRef ObjectTile(const Actor *a, int tile)
{
    return rooms[actor_number(a)][tile];
}
