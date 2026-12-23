/*
 * squeeze.c: see squeeze.h.
 *
 * What was there before is not written again but pointed at. The bytes are a row of steps, each one: how many new bytes follow, those, how many
 * are copied, and from how far back (two bytes). A number goes in bytes of seven bits, the lowest first, with the eighth set in all but the last.
 */
#include "net/squeeze.h"

#include <string.h>

enum { LEAST = 6, FAR = 0xFFFF, PLACES = 1 << 15 };

size_t squeeze_most(size_t bytes) { return bytes + bytes / 64 + 32; }

static u8 *put_number(u8 *to, size_t number)
{
    for (; number >= 0x80; number >>= 7)
        *to++ = (u8)(number | 0x80);
    *to++ = (u8)number;
    return to;
}

static u32 slot_of(const u8 *at)
{
    u32 word;

    memcpy(&word, at, sizeof word);
    return word * 2654435761u >> 17;
}
_Static_assert(PLACES == 1 << (32 - 17), "a slot for each number that slot_of() makes");

size_t squeeze(const u8 *from, size_t bytes, u8 *to)
{
    static u32 last[PLACES];                    /* where bytes like these were seen, and one more */
    u8 *const begin = to;
    size_t at = 0, fresh = 0;

    memset(last, 0, sizeof last);
    while (at + LEAST <= bytes) {
        u32 *seen = &last[slot_of(from + at)];
        size_t before = *seen, same = 0;

        *seen = (u32)at + 1;
        if (before != 0 && at - --before <= FAR)
            while (at + same < bytes && from[before + same] == from[at + same])
                same++;
        if (same < LEAST) {
            at++;
            continue;
        }
        to = put_number(to, at - fresh);
        memcpy(to, from + fresh, at - fresh);
        to = put_number(to + (at - fresh), same);
        *to++ = (u8)(at - before);
        *to++ = (u8)((at - before) >> 8);
        at += same;
        fresh = at;
    }
    to = put_number(to, bytes - fresh);
    memcpy(to, from + fresh, bytes - fresh);
    to = put_number(to + (bytes - fresh), 0);
    return (size_t)(to - begin);
}

static bool get_number(const u8 **from, const u8 *end, size_t *number)
{
    *number = 0;
    for (int shift = 0; shift < 35 && *from < end; shift += 7) {
        const u8 part = *(*from)++;

        *number |= (size_t)(part & 0x7F) << shift;
        if (!(part & 0x80))
            return true;
    }
    return false;
}

bool unsqueeze(const u8 *from, size_t bytes, u8 *to, size_t whole)
{
    const u8 *const end = from + bytes;
    size_t made = 0, fresh, same;

    while (get_number(&from, end, &fresh)) {
        size_t back;

        if (fresh > (size_t)(end - from) || fresh > whole - made)
            return false;
        memcpy(to + made, from, fresh);
        from += fresh;
        made += fresh;
        if (!get_number(&from, end, &same))
            return false;
        if (same == 0)
            return made == whole && from == end;
        if (end - from < 2 || same > whole - made)
            return false;
        back = (size_t)(from[0] | from[1] << 8);
        from += 2;
        if (back == 0 || back > made)
            return false;
        for (; same > 0; same--, made++)        /* it can reach into what it makes */
            to[made] = to[made - back];
    }
    return false;
}
