/* The 16 sets of 16 colors kept at $0600, and what fills them. */
#include "som.h"

enum { COLOR_SETS = 0x0600, SET_SIZE = 0x20, COLOR_BANK = 0xC2 };

/* Where a set lies in work RAM; only the low four bits of the number count. */
static u16 set_place(u16 set)
{
    return (u16)(((set & 0x000F) << 5) + COLOR_SETS);
}

/*
 * @routine C2:26AC EffectColorsLoad
 * WHAT IT DOES: Puts a list of 16 colors into one of the sets, by transfer.
 * HOW: $033F keeps which list each set holds; the table at D0:BB24 has the lists' addresses in bank C2.
 * WAITS: no.
 * Entry: colors, the list's number; set, the set's. Exit: the low byte of the list's offset in the table.
 */
u8 EffectColorsLoad(u16 colors, u16 set)
{
    u16 index = (u16)(colors << 1);

    wr8(colour_row_palettes + set, (u8)colors);
    wr16(WMADDL, set_place(set));
    wr16(A1T7L, rd16(color_lists + index));
    wr16(DAS7L, SET_SIZE);
    wr8(WMADDH, 0x00);
    wr8(DMAP7, 0x00);
    wr8(BBAD7, 0x80);
    wr8(A1B7, COLOR_BANK);
    wr8(MDMAEN, 0x80);
    return (u8)index;
}

/*
 * @routine C2:26F9 EffectColorsSet
 * WHAT IT DOES: Puts a list of 16 colors into one of the sets and notes that it is there.
 * HOW: $033F keeps which list each set holds; the copy itself is EffectColorsCopy.
 * WAITS: no.
 * Entry: colors, the list's number; set, the set's. Exit: the list's offset in the table.
 */
u16 EffectColorsSet(u16 colors, u16 set)
{
    wr8(colour_row_palettes + set, (u8)colors);
    return EffectColorsCopy(colors, (u8)set);
}

/*
 * @routine C2:2700 EffectColorsCopy
 * WHAT IT DOES: Copies a list of 16 colors into one of the sets without noting it.
 * HOW: Word by word through two pointers, so that it can be used while a transfer runs.
 * WAITS: no.
 * Entry: colors, the list's number; set, the set's. Exit: the list's offset in the table.
 */
u16 EffectColorsCopy(u16 colors, u8 set)
{
    u16 index = (u16)(colors << 1);

    wr16(actor_source, set_place(set));
    wr16(actor_script + 1, COLOR_BANK << 8);
    wr16(actor_script, rd16(color_lists + index));
    for (u16 at = 0; at < SET_SIZE; at += 2) {
        u16 color = rd16(rd24(actor_script) + at);

        wr16(AT(0x7E, rd16(actor_source)) + at, color);
    }
    return index;
}
