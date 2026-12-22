/* Whether something is there at this point of the story. */
#include "som.h"

/*
 * @routine C2:C757 EventFlagInRange
 * WHAT IT DOES: Tells whether an object of the map's table is allowed by the value of an event flag.
 * HOW: The first byte of the entry at $C808 is the number of the flag, the second holds the lowest value
 * in its high four bits and the highest in its low four. The value and both limits are left at $0000 to
 * $0002.
 * WAITS: no.
 * Entry: the entry's offset. Exit: the flag's value, c when it lies between the limits, both included.
 */
struct r_a16_c EventFlagInRange(u16 entry)
{
    u8 flag = rd8(place_table + 8 + entry);
    u8 value = rd8(event_flags + flag);
    wr8(scratch_a, value);
    u8 limits = rd8(place_table + 9 + entry);
    u8 highest = limits & 0x0F;
    u8 lowest = limits >> 4;
    wr8(scratch_b, highest);
    wr8(scratch_c, lowest);
    return (struct r_a16_c){ value, value >= lowest && value <= highest };
}
