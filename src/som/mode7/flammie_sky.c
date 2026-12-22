/* The sky in the show of Flammie's coming: its color line by line, the sun and the clouds. */
#include "som.h"

enum { MOST_LINES = 0x7F };     /* what one entry of a line table can stand for */

/*
 * @routine C6:41F6 FlightFlammieSkyLines
 * WHAT IT DOES: Makes the line tables that show the sky above and black below.
 * HOW: The table at $1000 always names color 0, the one at $1020 gives its value: the color at $48 for
 * the lines climbed ($4A), black for the rest of the 224. A stretch of 128 lines or more
 * takes two entries, the first with what is over 127. With nothing climbed the first entry has 0 lines,
 * which ends both tables at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieSkyLines(void)
{
    u32 number = flammie_sky_color_number_lines;
    u32 color = flammie_sky_color_lines;

    u8 sky = rd8(flammie_sky_climbed);
    if (sky <= MOST_LINES) {
        wr8(number, sky);
        wr8(color, sky);
        wr8(number + 1, 0);
        wr8(color + 1, rd8(flammie_sky_color));
        wr8(color + 2, rd8(flammie_sky_color + 1));
    } else {
        sky = (u8)(sky - MOST_LINES);
        wr8(number, sky);
        wr8(color, sky);
        wr8(number + 1, 0);
        wr8(number + 2, MOST_LINES);
        wr8(color + 3, MOST_LINES);
        wr8(number + 3, 0);
        u8 low = rd8(flammie_sky_color);
        wr8(color + 1, low);
        wr8(color + 4, low);
        u8 high = rd8(flammie_sky_color + 1);
        wr8(color + 2, high);
        wr8(color + 5, high);
        number += 2;
        color += 3;
    }
    number += 2;
    color += 3;

    u8 black = (u8)(0xE0 - rd8(flammie_sky_climbed));
    if (black <= MOST_LINES) {
        wr8(number, black);
        wr8(color, black);
        wr8(number + 1, 0);
        wr8(color + 1, 0);
        wr8(color + 2, 0);
        wr8(number + 2, 0);
        wr8(color + 3, 0);
    } else {
        black = (u8)(black - MOST_LINES);
        wr8(number, black);
        wr8(color, black);
        wr8(number + 1, 0);
        wr8(number + 2, MOST_LINES);
        wr8(color + 3, MOST_LINES);
        wr8(number + 3, 0);
        wr8(color + 1, 0);
        wr8(color + 2, 0);
        wr8(color + 4, 0);
        wr8(color + 5, 0);
        wr8(number + 4, 0);
        wr8(color + 6, 0);
    }
}

/* Where a thing in the sky is on the screen. False while it is above or below; one cut by the upper edge
   counts as above. */
static bool find_line(u16 place, u16 height, u8 *line)
{
    u16 end = (u16)(place + height);
    u16 view = rd16(flammie_view_top);

    if (end < view) {
        return false;
    }
    u16 top = (u16)(end - view - height);
    *line = (u8)top;
    return top < 0xE0;
}

static void move_and_add(u32 coordinate, int distance, u8 tile)
{
    wr8(coordinate, (u8)(rd8(coordinate) + distance));
    wr8(flammie_sprite_tile, tile);
    FlightFlammieAddSprite();
}

/*
 * @routine C6:4285 FlightFlammieDrawSky
 * WHAT IT DOES: Draws the sun and the sixteen clouds where the view has got to.
 * HOW: The upper edge of the view lies at $320 less the lines climbed. The sun, at line $D0 of the sky,
 * is four sprites of 16 by 16. Two lists at C7:FBA0 give 8 wide clouds of four small sprites and 8 round
 * ones of one large sprite, three bytes each: column, then line of the sky in 16 bits. A thing that is not
 * wholly below the upper edge is left out. $20 to $25 hold one sprite: column, size bits,
 * line, unused, tile, attributes. Last the sprites are put in the hardware's order.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightFlammieDrawSky(void)
{
    enum { CLOUDS = 8, CLOUD_BYTES = 3, LARGE = 2, SKY_BOTTOM = 0x320 };
    u8 line;

    wr16(flammie_sprite_count, 0);
    wr16(flammie_view_top, (u16)(SKY_BOTTOM - rd16(flammie_sky_climbed)));

    if (find_line(0xD0, 0x20, &line)) {
        wr8(flammie_sprite_line, line);
        wr8(flammie_sprite_column, 0xB4);
        wr8(flammie_sprite_size, LARGE);
        wr16(flammie_sprite_tile, 0);
        FlightFlammieAddSprite();
        move_and_add(flammie_sprite_column, 0x10, 0x02);
        move_and_add(flammie_sprite_line, 0x10, 0x22);
        move_and_add(flammie_sprite_column, -0x10, 0x20);
    }

    u32 cloud = flammie_wide_clouds;
    wr16(flammie_clouds_left, CLOUDS);
    do {
        if (find_line(rd16(cloud + 1), 0x10, &line)) {
            wr8(flammie_sprite_line, line);
            wr8(flammie_sprite_column, rd8(cloud));
            wr8(flammie_sprite_size, 0);
            wr16(flammie_sprite_tile, 4);
            FlightFlammieAddSprite();
            for (int part = 1; part < 4; part++) {
                wr8(flammie_sprite_column, (u8)(rd8(flammie_sprite_column) + 8));
                inc8(flammie_sprite_tile);
                FlightFlammieAddSprite();
            }
        }
        cloud += CLOUD_BYTES;
    } while (dec16(flammie_clouds_left) != 0);

    cloud = flammie_round_clouds;
    wr16(flammie_clouds_left, CLOUDS);
    do {
        if (find_line(rd16(cloud + 1), 0x20, &line)) {
            wr8(flammie_sprite_line, line);
            wr8(flammie_sprite_column, rd8(cloud));
            wr8(flammie_sprite_size, LARGE);
            wr16(flammie_sprite_tile, 8);
            FlightFlammieAddSprite();
        }
        cloud += CLOUD_BYTES;
    } while (dec16(flammie_clouds_left) != 0);

    FlightFlammieBuildSprites();
}
