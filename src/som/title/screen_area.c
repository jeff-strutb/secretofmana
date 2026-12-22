/* The part of a scene that is on the screen, as the title program notes it down. */
#include "som.h"

/* Keeps a number with a sign as a word, a byte at a time. */
static void keep_signed(u32 low, u32 high, u8 value)
{
    wr8(low, value);
    wr8(high, 0);
    if ((value & 0x80) != 0) {
        (void)dec8(high);
    }
}

/*
 * @routine E0:87DF TitleScreenAreaSet
 * WHAT IT DOES: Notes down two signed numbers and a width and height, 256 by 224 for both scenes that call
 * it, and takes 32 bytes of memory to go with them.
 * HOW: The numbers are made into words. Two bytes beside them become 0. Nothing in the program looks at any
 * of it again.
 * WAITS: no.
 * Entry: the two numbers, one in each byte of A; the width; the height. Exit: nothing.
 */
void TitleScreenAreaSet(u16 a, u16 width, u16 height)
{
    enum { ROOM = 0x20 };

    keep_signed(title_area_number_2, title_area_number_2 + 1, LO(a));
    keep_signed(title_area_number_1, title_area_number_1 + 1, HI(a));
    wr16(title_area_width, width);
    wr16(title_area_height, height);
    wr8(title_area_byte_1, 0);
    wr8(title_area_byte_2, 0);
    wr16(title_area_memory, TitleMemoryTake(ROOM));
}
