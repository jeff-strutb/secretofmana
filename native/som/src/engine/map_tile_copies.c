/* Tiles of the map that need a copy of their own: the copies have the numbers from 192 on. */
#include "engine/map_screen.h"

#include <stdio.h>
#include <stdlib.h>

enum { FIRST_COPY = 0xC0, COPIES = MAP_TILES - FIRST_COPY };

static int number_of(int copy)
{
    if (copy < 0 || copy >= COPIES) {
        fprintf(stderr, "the map wants more than %d copies of its tiles\n", (int)COPIES);
        exit(1);
    }
    return FIRST_COPY + copy;
}

/*
 * @routine C2:B517 MapTileCopyFirst
 * WHAT IT DOES: Makes a tile of the first layer anew, with the ground and the picture of another.
 */
int MapTileCopyFirst(int tile, int copy)
{
    int number = number_of(copy);

    g.map_tile_grounds[number] = g.map_tile_grounds[tile];
    g.map_tile_pictures[number] = g.map_tile_pictures[tile];
    return number;
}

/*
 * @routine C2:B55A MapTileCopySecond
 * WHAT IT DOES: The same for the second layer.
 */
int MapTileCopySecond(int tile, int copy)
{
    int number = number_of(copy);

    g.map_second_tile_grounds[number] = g.map_second_tile_grounds[tile];
    g.map_second_tile_pictures[number] = g.map_second_tile_pictures[tile];
    return number;
}
