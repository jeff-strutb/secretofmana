/* The order in which objects are drawn, so that the nearer ones cover the others. */
#include "som.h"

/*
 * @routine C0:E8D7 ObjectSortDrawOrder
 * WHAT IT DOES: Sorts all objects in use into two lists by how far down the
 * screen they stand, one list for each value of bit 0 of $0B in the record.
 * HOW: A list is 64 bytes: record offsets from its start, their y places from
 * byte 32, the number of bytes in use at 62. Each object, from the last record
 * down to the first, goes in after the last entry whose y is not greater than
 * its own (unsigned); the entries behind move up one place, from the back. Byte
 * 30 holds the place while they move. All twelve records are gone through, or
 * only the first six when bit 7 of $ED is set and bit 7 of $5C is not.
 * WAITS: no.
 * Entry: x is only handed back. Exit: a $FE00, x the place in the list of the
 * last object, or as given when there is none.
 */
struct r_a16_x16 ObjectSortDrawOrder(u8 x)
{
    enum {
        RECORD = 0x200, LAST_OF_ALL = 0x1600, LAST_OF_SIX = 0x0A00,
        LIST_0 = 0x0500, LIST_1 = 0x0540,
        HOLE = 30, DEPTH = 32, USED = 62
    };
    u16 place = x;

    wr16(draw_list_0_bytes, 0);
    wr16(draw_list_1_bytes, 0);
    u16 who = LAST_OF_ALL;
    if ((rd8(map_has_fights) & 0x80) && !(rd8(boss_flags) & 0x80)) {
        who = LAST_OF_SIX;
    }

    for (; !(who & 0x8000); who -= RECORD) {
        if (rd8(object_state + who) == 0) {
            continue;
        }
        u16 list = rd8(object_plane + who) & 1 ? LIST_1 : LIST_0;
        u16 depth = rd16(object_screen_y + who);

        place = rd16(DP(list, USED));
        while (place != 0 && depth < rd16(DP(list, HOLE + place))) {
            place -= 2;
        }
        if (place != rd16(DP(list, USED))) {
            wr16(DP(list, HOLE), place);
            u16 behind = rd16(DP(list, USED));
            behind -= rd16(DP(list, HOLE));
            for (u16 at = (u16)(place + behind - 2); ; at -= 2) {
                wr16(DP(list, at + 2), rd16(DP(list, at)));
                wr16(DP(list, DEPTH + at + 2), rd16(DP(list, DEPTH + at)));
                if (at == place) {
                    break;
                }
            }
        }
        wr16(DP(list, DEPTH + place), depth);
        wr16(DP(list, place), who);
        inc16(DP(list, USED));
        inc16(DP(list, USED));
    }
    return (struct r_a16_x16){ who, place };
}
