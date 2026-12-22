/* flight.c: the pictures of the flight: the creature's parts, the thing that hovers in the sky, and the heroes' icons of the status
   line. All of it lies at the same places in both versions. */
#include "convert.h"

#include <stdio.h>

/* The creature: a table of four links for each part, one for each way it is seen, along the flight and from above. A part
   with one picture is linked straight to it, one with two or three to a list of links. */
static const struct { const char *name; int listed; } creature_parts[] = {
    { "first", 0 }, { "second", 2 }, { "third", 2 }, { "fourth", 0 }, { "fifth", 0 }, { "last", 3 },
};

#define ICONS ((Place)0xD2C600)                 /* the three heroes, and the shapes they can be changed into */
#define ICON_BANK ((Place)0xD50000)
enum { ICON_COUNT = 16, ICON_TILES = 4, TILE_BYTES = 32 };

/* A picture: a byte with the rows in the high and the columns in the low digit, then a tile word for each sprite. */
static void creature(const Source *rom)
{
    static const char *const seen[] = { "views", "above" };
    Part *pictures = out_set("CREATURE_PICTURES", NULL);

    set_stretch(pictures, 0xC0A0B2, 0xC0A2BE);  /* the lists and pictures, between the tables */
    set_stretch(pictures, 0xC0A2EE, 0xC0A462);
    for (int way = 0; way < COUNT(seen); way++) {
        for (int part = 0; part < COUNT(creature_parts); part++) {
            char name[64];

            snprintf(name, sizeof name, "creature_%s_part_%s", creature_parts[part].name, seen[way]);
            Part *table = out_table(name, 0);
            for (int i = 0; i < table_count(table); i++) {
                Place to = near_to(table_at(table, i), u16_at(rom, table_at(table, i)));

                link_to(table, table_at(table, i), to, "CREATURE_PICTURES", 2);
                for (int number = 0; number < creature_parts[part].listed; number++)
                    link_to(pictures, to + 2 * number, near_to(to, u16_at(rom, to + 2 * number)), "CREATURE_PICTURES", 2);
            }
        }
    }
}

/* A picture: how many pieces, then for each a byte down, a byte across and a tile word. The two pieces that blink while
   the flight goes in have no number before them. */
static void hover(const Source *rom)
{
    static const char *const names[] = { "flight_hover_pictures", "flight_hover_blinks" };

    set_stretch(out_set("HOVER_PICTURES", NULL), 0xC2B7DA, 0xC2B8D6);
    for (int n = 0; n < COUNT(names); n++) {
        Part *table = out_table(names[n], 0);

        for (int i = 0; i < table_count(table); i++)
            link_to(table, table_at(table, i), near_to(table_at(table, i), u16_at(rom, table_at(table, i))), "HOVER_PICTURES", 2);
    }
}

/* The tiles themselves in place of their numbers: eleven bits for the tile in a bank, three for the bank. */
static void icons(const Source *rom, Part *s)
{
    for (int icon = 0; icon < ICON_COUNT; icon++) {
        set_item(s, icon);
        for (int tile = 0; tile < ICON_TILES; tile++) {
            unsigned word = u16_at(rom, ICONS + 2 * (icon * ICON_TILES + tile));
            Place at = ICON_BANK + ((Place)(word >> 12 & 7) << 16) + (word & 0x7FF) * TILE_BYTES;

            set_add(s, bytes_at(rom, at, TILE_BYTES), TILE_BYTES, NOWHERE);
        }
    }
}

void walk_flight(const Source *rom)
{
    creature(rom);
    hover(rom);
    icons(rom, out_set("STATUS_ICONS", NULL));
}
