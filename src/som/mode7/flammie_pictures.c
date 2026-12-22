/* The pictures and colors of the show of Flammie's coming. */
#include "som.h"

static void start_transfer(u16 bytes)
{
    wr16(DAS0L, bytes);
    wr8(MDMAEN, 1);
}

/* The transfer's source goes on where the one before ended. */
static void send_tile_row(u16 vram, u16 bytes)
{
    wr16(VMADDL, vram);
    start_transfer(bytes);
}

static void send_colors(u32 from, int count)
{
    for (int i = 0; i < count; i++) {
        wr8(CGDATA, rd8(from));
        wr8(CGDATA, rd8(from + 1));
        from += 2;
    }
}

/*
 * @routine C6:438F FlightFlammieLoadPictures
 * WHAT IT DOES: Fills video memory and the palette: Flammie for the Mode 7 layer, the sun and the clouds
 * for the sprites.
 * HOW: The Mode 7 map gets tiles 1 to 16 as a square of four by four in its upper left corner, all else
 * tile 0, with $20 as the tile number and the zero at $21 as the source of the filling. Tile 0 is left
 * empty; the others are packed at C6:6A00, two dots a byte, the low half first. The colors go out after the
 * start of a vertical blank; the first of them, the sky, is kept at $48. The sprite tiles from C6:6700 go to
 * the places in rows of sixteen where 16 by 16 sprites find them: the sun left, the clouds right of it.
 * WAITS: for the vertical blank, once.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieLoadPictures(void)
{
    enum { MAP_WIDTH = 0x80, SQUARE = 4, TILE_DOTS = 0x40, PACKED_BYTES = 0x200 };

    wr8(VMAIN, 0);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0);
    wr8(flammie_sprite_column, 1);
    wr8(flammie_sprite_size, 0);
    wr8(DMAP0, 0x08);
    wr8(BBAD0, LO(VMDATAL));
    wr16(A1T0L, PTR(flammie_sprite_size));
    wr8(A1B0, 0);
    for (int row = 0; row < SQUARE; row++) {
        for (int column = 0; column < SQUARE; column++) {
            wr8(VMDATAL, rd8(flammie_sprite_column));
            inc8(flammie_sprite_column);
        }
        start_transfer(MAP_WIDTH - SQUARE);
    }
    start_transfer((MAP_WIDTH - SQUARE) * MAP_WIDTH);

    wr8(VMAIN, 0x80);
    wr8(VMADDL, 0);
    wr8(VMADDH, 0);
    for (int dot = 0; dot < TILE_DOTS; dot++) {
        wr8(VMDATAH, 0);
    }
    for (u32 i = 0; i < PACKED_BYTES; i++) {
        u8 dots = rd8(flammie_picture + i);
        wr8(VMDATAH, dots & 0x0F);
        wr8(VMDATAH, dots >> 4);
    }

    FlightFlammieWaitColors();
    wr8(CGADD, 0);
    wr8(flammie_sky_color, rd8(flammie_colors));
    wr8(flammie_sky_color + 1, rd8(flammie_colors + 1));
    send_colors(flammie_colors, 16);
    wr8(CGADD, 0x80);
    send_colors(flammie_sky_sprite_colors, 8);

    wr16(VMADDL, 0x4000);
    wr8(DMAP0, 0x01);
    wr8(BBAD0, LO(VMDATAL));
    wr16(A1T0L, PTR(flammie_sky_tiles));
    wr8(A1B0, BANK(flammie_sky_tiles));
    start_transfer(0x80);
    send_tile_row(0x4100, 0x80);
    send_tile_row(0x4200, 0x80);
    send_tile_row(0x4300, 0x80);
    send_tile_row(0x4040, 0xC0);
    send_tile_row(0x4180, 0x40);
}
