/* The part of the map in which waiting objects come into play. */
#include "som.h"

/* Offsets and sizes in tiles. $00 takes the offset across and the width, the
   routine that works it out gets the offset down and the height. */
#define PAIR(size, offset) ((u16)((size) << 8 | (u8)(offset)))

/*
 * @routine C0:E058 ObjectAreaAhead
 * WHAT IT DOES: Chooses the strip outside the picture in which objects are looked
 * for, on the side the party walks to.
 * HOW: By the signs of the speeds of the hero whose record $BA names: a strip
 * along one side, or a corner when he walks at a slant. While he stands the four
 * sides take turns, each for four frames by $F4.
 * WAITS: no.
 * Entry: nothing. Exit: the area from $04 to $09.
 */
void ObjectAreaAhead(void)
{
    enum { LEFT, RIGHT, UP, DOWN, UP_LEFT, UP_RIGHT, DOWN_LEFT, DOWN_RIGHT };
    static const struct { u16 across, down; } strips[] = {
        [LEFT] = { PAIR(0x06, -8), PAIR(0x12, -2) },
        [RIGHT] = { PAIR(0x06, 18), PAIR(0x12, -2) },
        [UP] = { PAIR(0x14, -2), PAIR(0x06, -8) },
        [DOWN] = { PAIR(0x14, -2), PAIR(0x06, 18) },
        [UP_LEFT] = { PAIR(0x06, -8), PAIR(0x10, -8) },
        [UP_RIGHT] = { PAIR(0x06, 18), PAIR(0x10, -8) },
        [DOWN_LEFT] = { PAIR(0x06, -8), PAIR(0x10, 8) },
        [DOWN_RIGHT] = { PAIR(0x06, 18), PAIR(0x10, 8) },
    };

    u16 speeds = rd16(object_speed_x + rd16(leader_record));
    u8 across = LO(speeds), down = HI(speeds);
    u8 side;
    if (down == 0) {
        if (across == 0) {
            side = rd8(frame_counter) >> 2 & 0x03;
        } else {
            side = across & 0x80 ? LEFT : RIGHT;
        }
    } else if (down & 0x80) {
        side = across == 0 ? UP : across & 0x80 ? UP_LEFT : UP_RIGHT;
    } else {
        side = across == 0 ? DOWN : across & 0x80 ? DOWN_LEFT : DOWN_RIGHT;
    }
    wr16(scratch_a, strips[side].across);
    ObjectAreaAroundPicture(strips[side].down);
}

/*
 * @routine C0:E0EB ObjectAreaAtStart
 * WHAT IT DOES: Chooses the area in which objects are there from the start when a
 * place is entered.
 * HOW: The whole map when it has less than 10 objects, or less than 4 with bit 7
 * of $ED set, for then every one can have a record; else the picture and 8 tiles
 * around it.
 * WAITS: no.
 * Entry: nothing. Exit: the area from $04 to $09.
 */
void ObjectAreaAtStart(void)
{
    u8 count = rd8(place_count);
    u8 room = rd8(map_has_fights) & 0x80 ? 4 : 10;

    if (count < room) {
        wr16(scratch_e, 0);
        wr16(scratch_g, 0);
        wr16(scratch_i, 0xFFFF);
        return;
    }
    wr16(scratch_a, PAIR(0x20, -8));
    ObjectAreaAroundPicture(PAIR(0x20, -8));
}

/* The tile an edge of the area lies on. In the way back over the map's start the
   carry of the first sum goes into the second. */
static u8 edge_tile(u32 camera, u32 offset, u32 map_tiles)
{
    u8 tile = LO(rd16(camera) >> 4);
    bool back = (rd8(offset) & 0x80) != 0;
    bool carry = false;

    tile = add8(tile, rd8(offset), &carry);
    if (back) {
        if (tile & 0x80) {
            tile = add8(tile, rd8(map_tiles), &carry);
        }
    } else if (tile >= rd8(map_tiles)) {
        tile -= rd8(map_tiles);
    }
    return tile;
}

/*
 * @routine C0:E111 ObjectAreaAroundPicture
 * WHAT IT DOES: Works out an area of the map from its offset to the picture, for
 * both layers.
 * HOW: The corner is the layer's place in tiles plus the offset, wrapped at that
 * layer's size.
 * WAITS: no.
 * Entry: a the offset down in its low byte and the height in its high one, $00
 * the offset across, $01 the width. Exit: the corner on the first layer in $04
 * and $05, on the second in $06 and $07, width and height in $08 and $09.
 */
void ObjectAreaAroundPicture(u16 a)
{
    wr8(scratch_i + 1, HI(a));
    wr8(scratch_i, rd8(scratch_b));
    wr8(scratch_b, LO(a));
    wr8(scratch_e, edge_tile(map_scroll_x, scratch_a, layer_1_tiles_x));
    wr8(scratch_f, edge_tile(map_scroll_y, scratch_b, layer_1_tiles_y));
    wr8(scratch_g, edge_tile(map_second_scroll_x, scratch_a, layer_2_tiles_x));
    wr8(scratch_h, edge_tile(map_second_scroll_y, scratch_b, layer_2_tiles_y));
}
