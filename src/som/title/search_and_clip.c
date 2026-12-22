/* Sorted word tables and rectangles in the title program's bank 7F. */
#include "som.h"

/* A rectangle in bank 7F: four words. Right and bottom lie just outside. */
#define RECT_LEFT   title_record_head
#define RECT_TOP    (title_record_head + 2)
#define RECT_RIGHT  (title_record_head + 4)
#define RECT_BOTTOM (title_record_head + 6)

/*
 * @routine E0:C583 TitleSortedFind
 * WHAT IT DOES: Finds a word in a table of words sorted upwards, or the place where it belongs.
 * HOW: Halves the stretch between the first and the last place until the word is met or the stretch is
 * empty. The middle is made of the sum of two addresses, 17 bits of it, and brought to an even address, so
 * the table must start at one. The original also hands back Y, which is the word if it was found and 0 if
 * not.
 * WAITS: no.
 * Entry: how many words, the table's address in bank 7F, the word. Exit: the address where the word is, or
 * where it is to go.
 */
u16 TitleSortedFind(u16 count, u16 table, u16 wanted)
{
    u16 low = table, high, at = table;
    u16 bytes = (u16)(count << 1);

    if (bytes == 0) {
        return table;
    }
    high = (u16)(bytes + low);
    for (;;) {
        u16 here;

        at = (u16)(((u32)low + high) >> 1 & 0xFFFE);
        here = rd16(title_record_head + at);
        if (wanted == here) {
            return at;
        }
        if (wanted < here) {
            high = at;
        } else {
            at = (u16)(at + 2);
            low = at;
        }
        if (low == high) {
            return at;
        }
    }
}

/*
 * @routine E0:C5D1 TitleSortedInsert
 * WHAT IT DOES: Puts a word into a sorted table of words, making room for it.
 * HOW: Looks for the place, moves what lies from there on two bytes up, and stores the word. An empty table
 * takes the word at its start, and a word that is larger than all others goes to the end with no move. The
 * caller counts the words. Nothing in the program calls it.
 * WAITS: no.
 * Entry: how many words there are, the table's address in bank 7F, the word. Exit: nothing.
 */
void TitleSortedInsert(u16 count, u16 table, u16 word)
{
    u16 at = table;

    if (count != 0) {
        u16 before;

        at = TitleSortedFind(count, table, word);
        before = (u16)((u16)(at - table) >> 1);
        if (before != count) {
            TitleMemoryCopyDown((u16)((u16)(count - before) << 1), at, (u16)(at + 2));
        }
    }
    wr16(title_record_head + at, word);
}

/* The smaller, then the larger of two words. The second is read again when it is the one. */
static u16 smaller_of(u32 one, u32 other)
{
    u16 value = rd16(one);

    if (value < rd16(other)) {
        return value;
    }
    return rd16(other);
}

static u16 larger_of(u32 one, u32 other)
{
    u16 value = rd16(one);

    if (value >= rd16(other)) {
        return value;
    }
    return rd16(other);
}

/*
 * @routine E0:C621 TitleRectClip
 * WHAT IT DOES: Makes the rectangle that two rectangles have in common.
 * HOW: The smaller of the right and bottom edges, the larger of the left and top ones. If nothing is left
 * between them all four words become 0. The original leaves 1 in A for a real rectangle and 0 for an empty
 * one. Nothing in the program calls it.
 * WAITS: no.
 * Entry: where the result goes, the two rectangles, all in bank 7F. Exit: nothing.
 */
void TitleRectClip(u16 result, u16 one, u16 other)
{
    u16 right = smaller_of(RECT_RIGHT + one, RECT_RIGHT + other);
    u16 bottom = smaller_of(RECT_BOTTOM + one, RECT_BOTTOM + other);
    u16 left = larger_of(RECT_LEFT + one, RECT_LEFT + other);

    if (left < right) {
        u16 top = larger_of(RECT_TOP + one, RECT_TOP + other);

        if (top < bottom) {
            wr16(RECT_LEFT + result, left);
            wr16(RECT_TOP + result, top);
            wr16(RECT_RIGHT + result, right);
            wr16(RECT_BOTTOM + result, bottom);
            return;
        }
    }
    wr16(RECT_LEFT + result, 0);
    wr16(RECT_TOP + result, 0);
    wr16(RECT_RIGHT + result, 0);
    wr16(RECT_BOTTOM + result, 0);
}
