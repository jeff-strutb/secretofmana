/* The title program's screen registers: values set at any time and written in the vertical blank. */
#include "som.h"

/*
 * A record, four bytes, 64 of them from the address in title_register_pool. In a list they are named by their offset
 * in the pool, one byte, 0 for none, so the first is never used.
 */
#define RECORD_NUMBER title_record_head /* the register's low byte; in a free record the next free one's address */
#define RECORD_NEXT   (title_record_head + 1)
#define RECORD_VALUE  (title_record_head + 2)
#define RECORD_VALUE_HIGH (title_record_head + 3)
enum { RECORDS = 64, RECORD_BYTES = 4 };

/* The two lists' heads, by their addresses in bank 7F: made in every frame, and made once. */
enum { LIST_KEPT = 0x02DA, LIST_ONCE = 0x02DE };

/* What the table title_register_kinds says of a register. Any other number is the place of its 16 bits among the last
   values, for one that is written twice. */
enum { ONE_BYTE = 0, WITH_THE_NEXT = 1 };

/* The last values, one byte a register, from the address in title_register_values. */
enum { VALUES_BYTES = 0x60 };

/* The offset of the next record in a list, 0 at its end. */
static u16 next_in_list(u16 at)
{
    return rd16(RECORD_NEXT + at) & 0x00FF;
}

/*
 * @routine E0:BF6E TitleRegisterInit
 * WHAT IT DOES: Gets the memory for the screen registers' last values and for the records of new ones.
 * HOW: 96 bytes of 0 for the values, with the brightness, CGWSEL and COLDATA set to what they are at the
 * start; 256 bytes for the records, all but the first one chained as free. Both lists are empty.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleRegisterInit(void)
{
    u16 values = TitleMemoryTakeFilled(0x0000, VALUES_BYTES);
    u16 pool, at;
    int i;

    wr16(title_register_values, values);
    wr8(title_record_head + values, 0x0F);
    wr8(title_area_memory + values, 0x30);
    wr8(title_fixed_color_value + values, 0xE0);

    pool = TitleMemoryTake(RECORDS * RECORD_BYTES);
    wr16(title_register_pool, pool);
    at = (u16)(pool + RECORD_BYTES);
    wr16(title_register_free, at);
    for (i = 0; i < RECORDS - 2; i++) {
        u16 next = (u16)(at + RECORD_BYTES);

        wr16(RECORD_NUMBER + at, next);
        at = next;
    }
    wr16(RECORD_NUMBER + at, 0);
    wr16(title_register_once, 0);
    wr16(title_register_once_last, LIST_ONCE);
    wr16(title_register_kept, 0);
    wr16(title_register_kept_last, LIST_KEPT);
}

/*
 * @routine E0:BFDA TitleRegisterSetStart
 * WHAT IT DOES: Sets 38 screen registers to the values the program starts with.
 * HOW: A table in bank 7E has pairs of a register's low byte and its value; the value's high byte is 0.
 * WAITS: no.
 * Entry: nothing. Exit: the address behind the table.
 */
u16 TitleRegisterSetStart(void)
{
    enum { PAIRS_AT = VER(0x6072, 0x6083), PAIRS = 38 };
    u16 pair = PAIRS_AT;
    int i;

    for (i = 0; i < PAIRS; i++) {
        u16 record = TitleRegisterTake(rd8(AT(0x7E, pair))).x;

        wr8(RECORD_VALUE + record, rd8(AT(0x7E, pair) + 1));
        wr8(RECORD_VALUE_HIGH + record, 0);
        (void)TitleRegisterQueue(record);
        pair = (u16)(pair + 2);
    }
    return pair;
}

/*
 * @routine E0:C01E TitleRegisterValues
 * WHAT IT DOES: Tells where the screen registers' last values are. The first is the brightness.
 * HOW: Reads the address.
 * WAITS: no.
 * Entry: nothing. Exit: the address in bank 7F.
 */
u16 TitleRegisterValues(void)
{
    return rd16(title_register_values);
}

/*
 * @routine E0:C030 TitleRegisterTake
 * WHAT IT DOES: Takes a record for a new value of a screen register, with the last value in it.
 * HOW: Unhooks the first free one, with interrupts off, and writes the register's number into it. A table
 * says where the last value is: at the register's own number, or for one that is written twice at a place
 * of 16 bits. Always 16 bits are fetched.
 * WAITS: no.
 * Entry: the register's low byte in the low byte of A. Exit: the record's address in bank 7F in X, or 0 if
 * none is free. Of A only the high byte means anything: that of the last value, or as it came if there was
 * no record.
 */
struct r_a16_x16 TitleRegisterTake(u16 number)
{
    struct r_a16_x16 taken = { number, rd16(title_register_free) };
    u16 reg = LO(number), place, next;

    if (taken.x == 0) {
        return taken;
    }
    next = rd16(RECORD_NUMBER + taken.x);
    wr16(title_register_free, next);
    wr16(RECORD_NUMBER + taken.x, reg);

    place = rd16(title_register_kinds + reg) & 0x00FF;
    if (place == ONE_BYTE || place == WITH_THE_NEXT) {
        place = reg;
    }
    place = (u16)(place + rd16(title_register_values));
    taken.a = rd16(title_record_head + place);
    wr16(RECORD_VALUE + taken.x, taken.a);
    return taken;
}

/* Hooks a record in before the first free one. */
static void give_record(u16 record)
{
    u16 next = rd16(title_register_free);

    wr16(RECORD_NUMBER + record, next);
    wr16(title_register_free, record);
}

/*
 * @routine E0:C077 TitleRegisterGive
 * WHAT IT DOES: Gives a record back without its value being written.
 * HOW: Hooks it in before the first free one, with interrupts off. 0 is passed over. Nothing in the program
 * calls it.
 * WAITS: no.
 * Entry: the record's address in bank 7F. Exit: nothing.
 */
void TitleRegisterGive(u16 record)
{
    if (record != 0) {
        give_record(record);
    }
}

/*
 * @routine E0:C097 TitleRegisterQueue
 * WHAT IT DOES: Puts a record with a new value at the end of the list that the next vertical blank writes.
 * HOW: Its offset in the pool goes into the link byte of the last one, with interrupts off. 0 is passed over.
 * WAITS: no.
 * Entry: the record's address in bank 7F. Exit: A, of which only the high byte means anything: that of the
 * offset, always 0.
 */
u16 TitleRegisterQueue(u16 record)
{
    u16 offset, last;

    if (record == 0) {
        return 0;
    }
    offset = (u16)(record - rd16(title_register_pool));
    last = rd16(title_register_once_last);
    wr8(RECORD_NEXT + last, LO(offset));
    wr8(RECORD_NEXT + record, 0);
    wr16(title_register_once_last, record);
    return offset;
}

/* Counts a list's records. */
static u16 count_list(u16 at)
{
    u16 count = 0, offset;

    while ((offset = next_in_list(at)) != 0) {
        at = (u16)(offset + rd16(title_register_pool));
        count++;
    }
    return count;
}

/*
 * @routine E0:C0C2 TitleRegisterCount
 * WHAT IT DOES: Tells how many registers the coming vertical blank has to write. The interrupt uses it to
 * see how much time is left for transfers.
 * HOW: Goes through both lists.
 * WAITS: no.
 * Entry: nothing. Exit: the number.
 */
u8 TitleRegisterCount(void)
{
    u16 count = count_list(LIST_KEPT);

    count = (u16)(count + count_list(LIST_ONCE));
    return LO(count);
}

/* Writes a list's values to the hardware. Hands back the last register's number, or `x` if there is none. */
static u16 write_list(u16 at, u16 x)
{
    u16 offset;

    while ((offset = next_in_list(at)) != 0) {
        u16 reg, value;
        u8 kind;

        at = (u16)(offset + rd16(title_register_pool));
        reg = rd16(RECORD_NUMBER + at) & 0x00FF;
        value = rd16(RECORD_VALUE + at);
        wr8(INIDISP + reg, LO(value));
        kind = rd8(title_register_kinds + reg);
        if (kind != ONE_BYTE) {
            wr8(INIDISP + reg + (kind == WITH_THE_NEXT ? 1u : 0u), HI(value));
        }
        x = reg;
    }
    return x;
}

/*
 * @routine E0:C0FD TitleRegisterWrite
 * WHAT IT DOES: Writes the new values to the screen registers. The interrupt calls it in the vertical blank.
 * HOW: First the list whose records stay (nothing in the program ever hooks one in), then the one of those
 * to be written once. A table says for each register if its value is a byte, if the high byte belongs to
 * the next register, or if both go to the same one, low byte first.
 * WAITS: no.
 * Entry: X, which is handed back if there was nothing to write. Exit: the last register's low byte.
 */
u16 TitleRegisterWrite(u16 x)
{
    x = write_list(LIST_KEPT, x);
    return write_list(LIST_ONCE, x);
}

/* Writes a record's value among the last values. Hands back the register's number. */
static u16 keep_value(u16 record, u16 values)
{
    u32 kept = AT(0x7F, values);
    u16 reg = rd16(RECORD_NUMBER + record) & 0x00FF;
    u16 value = rd16(RECORD_VALUE + record);
    u8 kind;

    wr8(kept + reg, LO(value));
    kind = rd8(title_register_kinds + reg);
    if (kind == WITH_THE_NEXT) {
        wr8(kept + reg + 1, HI(value));
    } else if (kind != ONE_BYTE) {
        u8 low = rd8(kept + reg);
        u16 place = rd16(title_register_kinds + reg) & 0x00FF;

        wr16(kept + place, W(HI(value), low));
    }
    return reg;
}

/*
 * @routine E0:C18B TitleRegisterKeep
 * WHAT IT DOES: Notes the values that were just written as the registers' last ones and gives the records
 * back. The interrupt calls it after the writing.
 * HOW: Goes through both lists as TitleRegisterWrite does. A register that is written twice has its low byte
 * at its number and all 16 bits at another place. The second list's records go back one by one, each once
 * the next has been found, and the list is then empty.
 * WAITS: no.
 * Entry: X, which is handed back if there was nothing to note. Exit: the last register's low byte.
 */
u16 TitleRegisterKeep(u16 x)
{
    u16 values = rd16(title_register_values);
    u16 at = LIST_KEPT, offset;

    while ((offset = next_in_list(at)) != 0) {
        at = (u16)(offset + rd16(title_register_pool));
        x = keep_value(at, values);
    }

    at = LIST_ONCE;
    while ((offset = next_in_list(at)) != 0) {
        u16 record = (u16)(offset + rd16(title_register_pool));

        if (at != LIST_ONCE) {
            give_record(at);
        }
        x = keep_value(record, values);
        at = record;
    }
    if (at != LIST_ONCE) {
        give_record(at);
    }
    wr16(title_register_once, 0);
    wr16(title_register_once_last, LIST_ONCE);
    return x;
}
