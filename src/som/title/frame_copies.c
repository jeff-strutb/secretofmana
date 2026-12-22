/* Small copies in work RAM that the title program puts off to the vertical blank. */
#include "som.h"

/*
 * A copy's record, eight bytes, 32 of them from the address in title_copy_pool. Records are named by their offset
 * in the pool, one byte, 0 for none, so the first is never used.
 */
#define COPY_NEXT  title_record_head /* the next one: an offset in a list, an address while free */
#define COPY_TO    (title_record_head + 1) /* a 24-bit address */
#define COPY_TO_BANK (title_record_head + 3)
#define COPY_BYTES (title_record_head + 4) /* 0 for 256 */
#define COPY_FROM  (title_record_head + 5) /* the bytes themselves if there are up to three, or their 24-bit address */
#define COPY_FROM_BANK (title_record_head + 7)
enum { COPIES = 32, COPY_SIZE = 8 };

/* The two lists' heads, by their addresses in bank 7F. */
enum { LIST_KEPT = 0x02FA, LIST_ONCE = 0x02FE };

/*
 * @routine E0:C8C8 TitleCopyInit
 * WHAT IT DOES: Makes the pool of copy records and the two lists, empty.
 * HOW: Takes 256 bytes, chains the 31 records after the first one as free, and sets each list's last place
 * to its own head.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleCopyInit(void)
{
    u16 pool = TitleMemoryTake(COPIES * COPY_SIZE);
    u16 at;
    int i;

    wr16(title_copy_pool, pool);
    at = (u16)(pool + COPY_SIZE);
    wr16(title_copy_free, at);
    for (i = 0; i < COPIES - 2; i++) {
        u16 next = (u16)(at + COPY_SIZE);

        wr16(COPY_NEXT + at, next);
        at = next;
    }
    wr16(COPY_NEXT + at, 0);
    wr16(title_copy_once, 0);
    wr16(title_copy_once_last, LIST_ONCE);
    wr16(title_copy_kept, 0);
    wr16(title_copy_kept_last, LIST_KEPT);
}

/*
 * @routine E0:C915 TitleCopyTake
 * WHAT IT DOES: Takes a free copy record.
 * HOW: Unhooks the first of the free ones, with interrupts off, and sets its target bank to 7F and its count
 * to 0.
 * WAITS: no.
 * Entry: nothing. Exit: the record's address in bank 7F, or 0 if none is free.
 */
u16 TitleCopyTake(void)
{
    u16 copy = rd16(title_copy_free);

    if (copy != 0) {
        u16 next = rd16(COPY_NEXT + copy);

        wr16(title_copy_free, next);
        wr16(COPY_TO_BANK + copy, 0x007F);
    }
    return copy;
}

/*
 * @routine E0:C93A TitleCopyGive
 * WHAT IT DOES: Gives a copy record back.
 * HOW: Hooks it in before the first free one, with interrupts off. 0 is passed over.
 * WAITS: no.
 * Entry: the record's address in bank 7F. Exit: nothing.
 */
void TitleCopyGive(u16 copy)
{
    if (copy != 0) {
        u16 next = rd16(title_copy_free);

        wr16(COPY_NEXT + copy, next);
        wr16(title_copy_free, copy);
    }
}

/*
 * @routine E0:C95A TitleCopyQueue
 * WHAT IT DOES: Puts a filled copy record at the end of the list that the next vertical blank works off.
 * HOW: Its offset in the pool goes into the link byte of the last one, with interrupts off. 0 is passed over.
 * WAITS: no.
 * Entry: the record's address in bank 7F. Exit: nothing.
 */
void TitleCopyQueue(u16 copy)
{
    if (copy != 0) {
        u16 offset = (u16)(copy - rd16(title_copy_pool));
        u16 last = rd16(title_copy_once_last);

        wr8(COPY_NEXT + last, LO(offset));
        wr8(COPY_NEXT + copy, 0);
        wr16(title_copy_once_last, copy);
    }
}

/*
 * @routine E0:C985 TitleCopyRun
 * WHAT IT DOES: Makes one copy.
 * HOW: Up to three bytes come out of the record itself. More, up to 256, are moved from the address in the
 * record. An original bug lies there: it pushes each 24-bit address with the bank below the address, while
 * the mover wants it above, so the mover is given the bank as the address' low byte, and the address one
 * byte up. No record in the program is that long, so it does not show.
 * WAITS: no.
 * Entry: the record's address in bank 7F. Exit: nothing.
 */
void TitleCopyRun(u16 copy)
{
    u16 bytes = rd16(COPY_BYTES + copy) & 0x00FF;

    if (bytes == 0) {
        bytes = 0x0100;
    }
    if (bytes < 4) {
        u16 to = rd16(COPY_TO + copy);
        u8 bank = rd8(COPY_TO_BANK + copy);
        u16 i;

        for (i = 0; i < bytes; i++) {
            wr8(AT(bank, to) + i, rd8(COPY_FROM + (u16)(copy + i)));
        }
    } else {
        u16 from = rd16(COPY_FROM + copy);
        u8 from_bank = rd8(COPY_FROM_BANK + copy);
        u16 to = rd16(COPY_TO + copy);
        u8 to_bank = rd8(COPY_TO_BANK + copy);

        TitleMemoryCopyFar(W(LO(to), to_bank), HI(to), W(LO(from), from_bank), HI(from), bytes);
    }
}

/*
 * @routine E0:C9E5 TitleCopyRunAll
 * WHAT IT DOES: Makes all copies that are due. The interrupt calls it in the vertical blank.
 * HOW: Goes through the list whose records stay and are run every time (nothing in the program ever hooks one
 * in), then through the list of those to be made once, giving each record back. That list is then empty.
 * WAITS: no.
 * Entry: nothing. Exit: the last record's address, or the second list's head if it had none.
 */
u16 TitleCopyRunAll(void)
{
    u16 at = LIST_KEPT;
    u8 next = LO(rd16(COPY_NEXT + at));

    while (next != 0) {
        at = (u16)(next + rd16(title_copy_pool));
        TitleCopyRun(at);
        next = LO(rd16(COPY_NEXT + at));
    }
    at = LIST_ONCE;
    next = LO(rd16(COPY_NEXT + at));
    while (next != 0) {
        at = (u16)(next + rd16(title_copy_pool));
        TitleCopyRun(at);
        next = LO(rd16(COPY_NEXT + at));
        TitleCopyGive(at);
    }
    wr16(title_copy_once, 0);
    wr16(title_copy_once_last, LIST_ONCE);
    return at;
}
