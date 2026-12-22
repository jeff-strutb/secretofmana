/* Writing the game into a save slot, both copies at once. */
#include "som.h"

/*
 * A slot, counted from its start: 0 the mark $C5, 1 the checksum, 3 the names and what
 * lies with them ($80 bytes), $83 the event flags (256 of four bits), $103 the three
 * characters' values ($80 bytes each), $283 the head of each character's record (6 bytes
 * each), $295 and on the small things, $2B7 and $2B8 the save number, $2BB the mark $3A.
 */

/* One byte into both copies. Gives the next place. */
static u16 save_byte(u16 at, u8 value)
{
    wr8(save_memory + at, value);
    wr8(save_memory + 4096 + at, value);
    return (u16)(at + 1);
}

/* A run of bytes into both copies. */
static u16 save_bytes(u16 at, u32 from, u8 count)
{
    u8 i;

    for (i = 0; i < count; i++) {
        at = save_byte(at, rd8(AT(BANK(from), from + i)));
    }
    return at;
}

/*
 * @routine C7:55D6 SaveWriteSlot
 * WHAT IT DOES: Saves the game in the slot chosen.
 * HOW: Writes everything in the order the slot keeps it, each byte into both copies, then the
 * save number, the word from $7E:0108, and last the checksum and the two marks.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SaveWriteSlot(void)
{
    u16 slot = SaveFindChosenSlot();
    u16 at = (u16)(slot + 3);

    at = SaveWriteBlock(at, 0xCC00);
    at = SaveWriteFlags(at, 0xCF00);
    at = SaveWriteBlock(at, 0xE180);
    at = SaveWriteBlock(at, 0xE380);
    at = SaveWriteBlock(at, 0xE580);
    at = SaveWriteHeads(at);
    at = SaveWriteThree(at);
    at = SaveWriteLeader(at);
    at = SaveWriteSeventeen(at);
    at = SaveWritePair(at);
    SaveWriteTwelve(at);
    at = SaveWriteNumber();
    SaveWriteLastWord(at);
    SaveWriteMarks(slot);
}

/*
 * @routine C7:5618 SaveWriteNumber
 * WHAT IT DOES: Gives the save its number, one more than the last one, and tells all slots.
 * HOW: Takes the number kept in the first good slot, adds one (after 99 comes 1), writes it twice
 * into the slot chosen and hands it on to every good slot.
 * WAITS: no.
 * Entry: nothing. Exit: where the slot starts.
 */
u16 SaveWriteNumber(void)
{
    enum { NUMBER_END = 100 };
    u8 number;
    u16 slot;

    wr8(menu_work_word, rd8(menu_choice));
    SaveFindNumber();
    number = (u8)(rd8(menu_count_rows) + 1);
    if (number >= NUMBER_END) {
        number = 1;
    }
    wr8(menu_count_rows, number);
    wr8(menu_choice, rd8(menu_work_word));
    slot = SaveFindChosenSlot();
    wr8(save_memory + 695 + slot, number);
    wr8(save_memory + 4791 + slot, number);
    wr8(save_memory + 696 + slot, number);
    wr8(save_memory + 4792 + slot, number);
    SaveShareNumber();
    wr8(menu_choice, rd8(menu_work_word));
    return slot;
}

/*
 * @routine C7:5653 SaveShareNumber
 * WHAT IT DOES: Writes the newest save number into every good slot.
 * HOW: A slot has two numbers: its own at $2B7, which stays, and the newest of all at $2B8, which is
 * written here. The slot's checksum is made again. The choice is used to count the slots.
 * WAITS: no.
 * Entry: the number at $7E:A175. Exit: nothing.
 */
void SaveShareNumber(void)
{
    u8 left;

    wr8(menu_choice, 0);
    for (left = 4; left != 0; left--) {
        (void)SavePickCopy();
        if ((rd8(menu_state) & 0x04) == 0) {
            u16 slot = SaveFindChosenSlot();
            u8 number = rd8(menu_count_rows);

            wr8(save_memory + 696 + slot, number);
            wr8(save_memory + 4792 + slot, number);
            SaveWriteMarks(slot);
        }
        clear8(menu_state, 0x04);
        inc8(menu_choice);
    }
}

/*
 * @routine C7:5682 SaveFindNumber
 * WHAT IT DOES: Finds the number of the newest save.
 * HOW: Every good slot has it, so the first good one will do; 0 when there is none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the number is at $7E:A175.
 */
void SaveFindNumber(void)
{
    u8 number = 0;
    u8 next;

    wr8(menu_choice, 0);
    do {
        u16 slot = SavePickCopy();

        if ((rd8(menu_state) & 0x04) == 0) {
            number = rd8(save_memory + 696 + slot);
            break;
        }
        clear8(menu_state, 0x04);
        next = (u8)(rd8(menu_choice) + 1);
        wr8(menu_choice, next);
    } while (next != 4);
    wr8(menu_count_rows, number);
}

/*
 * @routine C7:56A9 SaveWriteMarks
 * WHAT IT DOES: Makes a slot good: its two marks and its checksum, in both copies.
 * HOW: $C5 at the start, $3A at the end, then the sum of the first copy for both.
 * WAITS: no.
 * Entry: where the slot starts. Exit: nothing.
 */
void SaveWriteMarks(u16 slot)
{
    u16 sum;

    wr8(save_memory + slot, 0xC5);
    wr8(save_memory + 4096 + slot, 0xC5);
    wr8(save_memory + 699 + slot, 0x3A);
    wr8(save_memory + 4795 + slot, 0x3A);
    SaveAddUp(slot);
    sum = rd16(menu_scratch);
    wr16(save_memory + 1 + slot, sum);
    wr16(save_memory + 4097 + slot, sum);
}

/*
 * @routine C7:56D0 SaveWriteLastWord
 * WHAT IT DOES: Saves the word at $7E:0108.
 * HOW: Into both copies, at $2B9.
 * WAITS: no.
 * Entry: where the slot starts. Exit: nothing.
 */
void SaveWriteLastWord(u16 slot)
{
    u16 value = rd16(door_kept);

    wr16(save_memory + 697 + slot, value);
    wr16(save_memory + 4793 + slot, value);
}

/*
 * @routine C7:56E1 SaveWriteBlock
 * WHAT IT DOES: Saves $80 bytes of work RAM.
 * HOW: Byte by byte into both copies.
 * WAITS: no.
 * Entry: the place in the slot; the address in bank 7E. Exit: the next place.
 */
u16 SaveWriteBlock(u16 at, u16 from)
{
    return save_bytes(at, at_pointer + from, 0x80);
}

/*
 * @routine C7:56F6 SaveWriteFlags
 * WHAT IT DOES: Saves the 256 event flags in half the room.
 * HOW: Each flag is four bits in a byte of its own; two go into one byte, the first one on top.
 * WAITS: no.
 * Entry: the place in the slot; the flags' address in bank 7E. Exit: the next place.
 */
u16 SaveWriteFlags(u16 at, u16 from)
{
    wr8(menu_count_rows, 0x80);
    do {
        u8 low;

        wr8(pad_setup_bits, (u8)(rd8(at_pointer + from) << 4));
        low = rd8(at_pointer + 1 + from) & 0x0F;
        at = save_byte(at, low | rd8(pad_setup_bits));
        from = (u16)(from + 2);
    } while (dec8(menu_count_rows) != 0);
    return at;
}

/*
 * @routine C7:571E SaveWriteHeads
 * WHAT IT DOES: Saves the first six bytes of the three characters' records.
 * HOW: One after the other.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveWriteHeads(u16 at)
{
    at = SaveWriteSix(at, 0xE000);
    at = SaveWriteSix(at, 0xE200);
    return SaveWriteSix(at, 0xE400);
}

/*
 * @routine C7:5731 SaveWriteThree
 * WHAT IT DOES: Saves the three bytes at $7E:00EE.
 * HOW: Byte by byte into both copies.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveWriteThree(u16 at)
{
    return save_bytes(at, pad_layouts, 3);
}

/*
 * @routine C7:574F SaveWriteLeader
 * WHAT IT DOES: Saves which character the leading player controls.
 * HOW: Takes the first of the three players' bytes whose top bit is set and keeps its low half, the
 * bit of the character; 1, the first character, when there is none.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveWriteLeader(u16 at)
{
    u8 leader = rd8(player_hero_bits);

    if ((leader & 0x80) == 0) {
        leader = rd8(player_hero_bits + 1);
        if ((leader & 0x80) == 0) {
            leader = rd8(player_hero_bits + 2);
            if ((leader & 0x80) == 0) {
                leader = 1;
            }
        }
    }
    return save_byte(at, leader & 0x0F);
}

/*
 * @routine C7:576F SaveWriteSeventeen
 * WHAT IT DOES: Saves the 17 bytes at $7E:A23E.
 * HOW: Byte by byte into both copies.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveWriteSeventeen(u16 at)
{
    return save_bytes(at, skin_main_colour, 17);
}

/*
 * @routine C7:5787 SaveWriteTwelve
 * WHAT IT DOES: Saves the 12 bytes at $7E:A24F, the three grid settings among them.
 * HOW: Byte by byte into both copies. The last one lies where the save number goes, which is
 * written over it.
 * WAITS: no.
 * Entry: the place in the slot. Exit: nothing.
 */
void SaveWriteTwelve(u16 at)
{
    (void)save_bytes(at, skin_backgrounds, 12);
}

/*
 * @routine C7:579F SaveWritePair
 * WHAT IT DOES: Saves the word at $7E:A25A.
 * HOW: The whole word into the first copy, then into the second.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveWritePair(u16 at)
{
    u16 value = rd16(saved_map);

    wr16(save_memory + at, value);
    wr16(save_memory + 4096 + at, value);
    return (u16)(at + 2);
}

/*
 * @routine C7:57B1 SaveWriteSix
 * WHAT IT DOES: Saves six bytes of work RAM.
 * HOW: Byte by byte into both copies.
 * WAITS: no.
 * Entry: the place in the slot; the address in bank 7E. Exit: the next place.
 */
u16 SaveWriteSix(u16 at, u16 from)
{
    return save_bytes(at, at_pointer + from, 6);
}

/*
 * @routine C7:57C6 SaveFindChosenSlot
 * WHAT IT DOES: Finds the slot chosen.
 * HOW: Its number times $400.
 * WAITS: no.
 * Entry: nothing. Exit: where the slot starts, counted from $30:6000.
 */
u16 SaveFindChosenSlot(void)
{
    return (u16)((rd16(menu_choice) & 0x00FF) << 10);
}
