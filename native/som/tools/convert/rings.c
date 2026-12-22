/* rings.c: what the ring menus' logic needs that lies in the cartridge in another form: the angles of the entries, the ailments that
   forbid a ring, the points of the items. All three lie at the same place in both versions. */
#include "convert.h"

#define ANGLE_LISTS ((Place)0xD8FF18)           /* for each number of entries, 1 to 12, a link to its list of angles, in the same bank */
#define REFUSALS ((Place)0xD9FD10)              /* for each ring four bytes: the routine that asks, and the ailments */
#define ITEM_POINTS ((Place)0xD04152)           /* one byte in a record of 16 for each item */
enum { ENTRIES = 12, FULL_TURN = 1024, RINGS = 7, ITEM_SIZE = 16, ITEMS = 13 };

/* Row n has the angles of n + 1 entries, and 0 behind them, where nobody looks. */
static void angles(const Source *rom, Part *table)
{
    for (int row = 0; row < ENTRIES; row++) {
        Place at = ANGLE_LISTS + 2 * row, first = near_to(at, u16_at(rom, at));
        Bytes made = { 0 };

        for (int i = 0; i <= row; i++) {
            unsigned angle = u16_at(rom, first + 2 * i);

            if (angle >= FULL_TURN)
                stop("%06llX: angle %04X is more than a full turn", (unsigned long long)first + 2 * i, angle);
            put16(&made, angle);
        }
        put_zeros(&made, (size_t)(2 * (ENTRIES - row - 1)));
        table_add(table, made.data, made.count);
    }
}

void walk_rings(const Source *rom)
{
    angles(rom, out_table("ring_angles", 2 * ENTRIES));

    Part *refusals = out_table("ring_refusal_ailments", 2), *points = out_table("item_points", 1);
    for (int ring = 0; ring < RINGS; ring++)
        table_add(refusals, bytes_at(rom, REFUSALS + 4 * ring + 2, 2), 2);
    for (int item = 0; item < ITEMS; item++)
        table_add(points, bytes_at(rom, ITEM_POINTS + ITEM_SIZE * item, 1), 1);
}
