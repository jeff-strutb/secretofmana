/* Tiles of the map that need a copy of their own: the copies get the tile numbers from $C0 on. */
#include "som.h"

/* The new tile's number goes into the map, and the next copy goes behind this one. */
static void put_copy(u16 field)
{
    u8 number = rd8(work_i) >> 2 | 0xC0;
    wr8(AT(0x7F, rd16(work_a)) + field, number);
    wr16(work_i, (u16)(rd16(work_i) + 4));
}

/*
 * @routine C2:B517 MapTileCopyFirst
 * WHAT IT DOES: Gives a field of the first layer a tile of its own, a copy of the one it has.
 * HOW: A tile has four bytes of ground at $7F:B800 and four words of picture at $7F:C000. Both are
 * copied to the next free tile of the last 64, whose number then goes into the map.
 * WAITS: no.
 * Entry: four times the tile's number, the field in the row whose address is in $10, four times the number
 * of copies so far in $18. Exit: nothing; $18 is 4 more.
 */
void MapTileCopyFirst(u16 tile, u16 field)
{
    u16 copy = rd16(work_i);
    wr16(map_tile_grounds + 768 + copy, rd16(map_tile_grounds + tile));
    wr16(map_tile_grounds + 770 + copy, rd16(map_tile_grounds + 2 + tile));
    u16 from = (u16)(tile << 1);
    u16 to = (u16)(copy << 1);
    wr16(map_tile_pictures + 1536 + to, rd16(map_tile_pictures + from));
    wr16(map_tile_pictures + 1538 + to, rd16(map_tile_pictures + 2 + from));
    wr16(map_tile_pictures + 1540 + to, rd16(map_tile_pictures + 4 + from));
    wr16(map_tile_pictures + 1542 + to, rd16(map_tile_pictures + 6 + from));
    put_copy(field);
}

/*
 * @routine C2:B55A MapTileCopySecond
 * WHAT IT DOES: The same for the second layer.
 * HOW: The ground is at $7F:BC00 there and the pictures at $7F:C800.
 * WAITS: no.
 * Entry: four times the tile's number, the field in the row whose address is in $10, four times the number
 * of copies so far in $18. Exit: nothing; $18 is 4 more.
 */
void MapTileCopySecond(u16 tile, u16 field)
{
    u16 copy = rd16(work_i);
    wr16(map_second_tile_grounds + 768 + copy, rd16(map_second_tile_grounds + tile));
    wr16(map_second_tile_grounds + 770 + copy, rd16(map_second_tile_grounds + 2 + tile));
    u16 from = (u16)(tile << 1);
    u16 to = (u16)(copy << 1);
    wr16(map_second_tile_pictures + 1536 + to, rd16(map_second_tile_pictures + from));
    wr16(map_second_tile_pictures + 1538 + to, rd16(map_second_tile_pictures + 2 + from));
    wr16(map_second_tile_pictures + 1540 + to, rd16(map_second_tile_pictures + 4 + from));
    wr16(map_second_tile_pictures + 1542 + to, rd16(map_second_tile_pictures + 6 + from));
    put_copy(field);
}
