/* Which save slots are good: the mark, the checksum and the second copy of each. */
#include "som.h"

/*
 * A slot takes $400 bytes of save memory from $30:6000 on, and its second copy lies $1000
 * further. In $7E:A215 a slot has two bits, the first slot the lowest two: the low bit is
 * set when the first copy is bad, the high one when the second is.
 */
enum { SLOTS = 4, SLOT_SIZE = 0x0400, SECOND_COPY = 0x1000 };

/* One place to the right in memory. Gives the bit that fell out. */
static bool rotate_in(u32 place, bool in)
{
    u8 old = rd8(place);

    wr8(place, (u8)(old >> 1 | (in ? 0x80 : 0)));
    return old & 1;
}

/*
 * @routine C7:5BCA SaveCheckSlots
 * WHAT IT DOES: Finds out which copies of the four save slots can be used.
 * HOW: Clears both bytes of marks, looks for the two fixed marks in every copy, compares the
 * copies, and last checks the sums. The last step pushes out everything the comparison
 * wrote, so only the marks and the sums count.
 * WAITS: no.
 * Entry: Y, kept for the caller. Exit: Y, what the comparison left. The marks are at $7E:A215.
 */
u16 SaveCheckSlots(u16 y)
{
    struct r_y16_c compared;
    bool c;

    wr8(save_bad_copies, 0);
    wr8(save_bad_copies_shifted, 0);
    c = SaveCheckMarks();
    compared = SaveCompareCopies(y, c);
    SaveCheckSums(compared.c);
    return compared.y;
}

/*
 * @routine C7:5BDA SaveCheckMarks
 * WHAT IT DOES: Looks for the fixed marks in both copies of all four slots.
 * HOW: First copy, second copy, next slot; each adds its bit to $7E:A216 from the top.
 * WAITS: no.
 * Entry: nothing. Exit: the carry, always clear: the last sum, $C00 + $400, does not overflow.
 */
bool SaveCheckMarks(void)
{
    u16 slot = 0;

    wr8(menu_count_rows, SLOTS);
    do {
        SaveCheckMark(slot);
        SaveCheckMark((u16)(slot + SECOND_COPY));
        slot = (u16)(slot + SLOT_SIZE);
    } while (dec8(menu_count_rows) != 0);
    return false;
}

/*
 * @routine C7:5C04 SaveCheckMark
 * WHAT IT DOES: Looks for the fixed marks in one copy of a slot.
 * HOW: The first byte must be $C5 and the last one $3A. The answer goes into $7E:A216 from the
 * top: 1 for a copy without the marks.
 * WAITS: no.
 * Entry: where the copy starts, counted from $30:6000. Exit: nothing.
 */
void SaveCheckMark(u16 copy)
{
    bool bad = true;

    if (rd8(save_memory + copy) == 0xC5) {
        bad = rd8(save_memory + 699 + copy) != 0x3A;
    }
    (void)rotate_in(save_bad_copies_shifted, bad);
}

/*
 * @routine C7:5C1F SaveCheckSums
 * WHAT IT DOES: Checks the sums of all four slots.
 * HOW: Slot by slot, both copies each time.
 * WAITS: no.
 * Entry: the carry, which the first rotation takes in. Exit: nothing.
 */
void SaveCheckSums(bool c)
{
    u16 slot = 0;

    wr8(menu_count_rows, SLOTS);
    do {
        SaveCheckSum(slot, c);
        slot = (u16)(slot + SLOT_SIZE);
        c = false;                              /* the sum never passes $1000 */
    } while (dec8(menu_count_rows) != 0);
}

/*
 * @routine C7:5C3B SaveCheckSum
 * WHAT IT DOES: Checks the sums of both copies of one slot.
 * HOW: Takes the copy's bit out of $7E:A216; a copy that has its marks is added up and the sum
 * compared with the one stored. The answer goes into $7E:A215 from the top: 1 for a bad copy.
 * WAITS: no.
 * Entry: where the slot starts; the carry, which goes in at the top of $7E:A216. Exit: nothing.
 */
void SaveCheckSum(u16 copy, bool c)
{
    u8 left;

    for (left = 2; left != 0; left--) {
        bool bad = rotate_in(save_bad_copies_shifted, c);

        if (!bad) {
            u8 sum;

            SaveAddUp(copy);
            sum = rd8(menu_scratch);
            bad = sum != rd8(save_memory + 1 + copy);
            if (!bad) {
                sum = rd8(menu_scratch + 1);
                bad = sum != rd8(save_memory + 2 + copy);
            }
        }
        (void)rotate_in(save_bad_copies, bad);
        c = false;
        copy = add16(copy, SECOND_COPY, &c);
    }
}

/*
 * @routine C7:5C74 SaveCompareCopies
 * WHAT IT DOES: Compares the first $2BB bytes of the two copies of each slot.
 * HOW: Only where both copies have their marks. Two bits go into $7E:A215 from the top. Both are 1
 * for a slot with a bad copy or with a difference. For two equal copies the compare
 * has left the carry set and nothing clears it, so a 1 goes in there too, with the byte's old
 * low bit above it; no harm, since the check of the sums that follows writes all eight bits
 * again. $7E:A216 is used up on the way and put back.
 * WAITS: no.
 * Entry: Y, kept for the caller; the carry, which the first rotation takes in. Exit: Y, the
 * bytes left of the last comparison, or as it came if there was none; the carry, always clear.
 */
struct r_y16_c SaveCompareCopies(u16 y, bool c)
{
    enum { COMPARED = 0x02BB };
    struct r_y16_c result;
    u8 marks = rd8(save_bad_copies_shifted);
    u16 slot = 0;
    u8 left;

    wr8(menu_count_rows, SLOTS);
    do {
        u8 bits = rd8(save_bad_copies_shifted);
        bool first_bad = bits & 1;
        bool second_bad = bits & 2;
        bool same = false;

        /* two rotations through the carry */
        wr8(save_bad_copies_shifted, (u8)(bits >> 2 | (c ? 0x40 : 0) | (first_bad ? 0x80 : 0)));
        if (!first_bad && !second_bad) {
            u16 at = slot;

            same = true;
            for (y = COMPARED; y != 0; y--) {
                u8 one = rd8(save_memory + at);

                if (one != rd8(save_memory + 4096 + at)) {
                    same = false;
                    break;
                }
                at = (u16)(at + 1);
            }
        }
        bits = rd8(save_bad_copies);
        if (same) {
            wr8(save_bad_copies, (u8)(bits >> 2 | 0x40 | (bits & 1) << 7));
        } else {
            wr8(save_bad_copies, (u8)(bits >> 2 | 0xC0));
        }
        slot = (u16)(slot + SLOT_SIZE);
        c = false;
        left = (u8)(rd8(menu_count_rows) - 1);
        wr8(menu_count_rows, left);
    } while (left != 0);
    wr8(save_bad_copies_shifted, marks);
    result.y = y;
    result.c = false;
    return result;
}

/*
 * @routine C7:5CDC SaveAddUp
 * WHAT IT DOES: Makes the checksum of one copy of a slot.
 * HOW: Adds the $2B8 bytes after the sum's own place, as 16 bits.
 * WAITS: no.
 * Entry: where the copy starts, counted from $30:6000. Exit: nothing; the sum is at $7E:A173.
 */
void SaveAddUp(u16 copy)
{
    wr16(menu_count_inner, 0x02B8);
    wr16(menu_scratch, 0);
    do {
        u16 value = rd16(save_memory + 3 + copy) & 0x00FF;

        wr16(menu_scratch, (u16)(value + rd16(menu_scratch)));
        copy = (u16)(copy + 1);
    } while (dec16(menu_count_inner) != 0);
}

/*
 * @routine C7:5D00 SaveFindShownSlot
 * WHAT IT DOES: Finds the slot the screen shows, in the copy to be read.
 * HOW: The slot's number times $400; $1000 more when the lowest mark says the first copy is bad.
 * The marks have been moved down to this slot before.
 * WAITS: no.
 * Entry: nothing. Exit: where the copy starts, counted from $30:6000.
 */
u16 SaveFindShownSlot(void)
{
    u16 copy = (u16)((rd16(window_kind) & 0x00FF) << 10);

    if (rd16(save_bad_copies_shifted) & 1) {
        copy = (u16)(copy + SECOND_COPY);
    }
    return copy;
}
