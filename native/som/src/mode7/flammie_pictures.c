/* The pictures and colours of the show of Flammie's coming. */
#include "mode7/flammie_parts.h"

#include <string.h>

#include "data/data.h"
#include "video/video.h"

enum { SQUARE = 4, TILES = SQUARE * SQUARE, TILE_DOTS = 64, TILE_BYTES = 32 };
enum { COLOURS = 16, SPRITE_COLOURS = 8, FIRST_SPRITE_COLOUR = 128 };

/* Flammie's tiles, 1 to 16, as a square in the upper left corner of the ground. All else is tile 0, which is empty. */
static void load_flammie(void)
{
    u8 dots[TILES + 1][TILE_DOTS];
    u8 numbers[TILES];

    memset(dots[0], 0, sizeof dots[0]);
    for (int i = 0; i < TILES * TILE_DOTS; i++) {
        u8 pair = data.flammie_picture[i / 2];
        dots[1 + i / TILE_DOTS][i % TILE_DOTS] = i & 1 ? pair >> 4 : pair & 0x0F;
    }
    video_ground_tiles(TILES_GROUND, 0, dots, TILES + 1);

    for (int i = 0; i < TILES; i++)
        numbers[i] = (u8)(1 + i);
    video_map_fill(MAP_GROUND, 0);
    video_map_tiles(MAP_GROUND, 0, 0, SQUARE, SQUARE, numbers);
}

/* The tiles of the sun and the clouds go where sprites of 16 by 16 find them, in rows of sixteen. */
static void load_sky(void)
{
    static const struct { u8 to, count; } parts[] = {
        { 0x00, 4 }, { 0x10, 4 }, { 0x20, 4 }, { 0x30, 4 },     /* the sun */
        { 0x04, 6 }, { 0x18, 2 }                                /* the wide cloud and the round one */
    };
    const u8 *from = data.flammie_sky_tiles;

    for (int i = 0; i < COUNT(parts); i++) {
        video_tiles(TILES_SPRITES, parts[i].to, from, parts[i].count);
        from += parts[i].count * TILE_BYTES;
    }
}

/*
 * @routine C6:438F FlightFlammieLoadPictures
 * WHAT IT DOES: Loads Flammie for the ground, the sun and the clouds for the sprites, and their colours. The first colour
 * is the sky.
 */
u16 FlightFlammieLoadPictures(void)
{
    u16 colours[COLOURS], sprite_colours[SPRITE_COLOURS];

    load_flammie();
    for (int i = 0; i < COLOURS; i++)
        colours[i] = data.flammie_colors[i];
    for (int i = 0; i < SPRITE_COLOURS; i++)
        sprite_colours[i] = data.flammie_sky_sprite_colors[i];
    video_colours(0, COLOURS, colours);
    video_colours(FIRST_SPRITE_COLOUR, SPRITE_COLOURS, sprite_colours);
    load_sky();
    return colours[0];
}
