/* The title program's memory: bank 7F from $0000 to $7FFF in 256 pages of 128 bytes. */
#include "som.h"

/* Two tables of a byte a page. The first says how many pages of a block are left from this one on, 0 for a
   free page; the second which thread took it. */
#define PAGES_LEFT  title_pages_left
#define PAGE_OWNERS title_page_owners
enum { PAGES = 256, PAGE_BYTES = 128, PAGE_SHIFT = 7 };

/*
 * @routine E0:AF3C TitleMemoryInit
 * WHAT IT DOES: Clears the start of bank 7F, where the program's variables are, and sets it apart from the
 * memory that is given out.
 * HOW: Fills it with 0, the page tables too, and takes its pages as the first block.
 * WAITS: no.
 * Entry: how many bytes the variables have. Exit: nothing.
 */
void TitleMemoryInit(u16 bytes)
{
    TitleMemoryFill(0, 0x0000, bytes);
    (void)TitleMemoryTake(bytes);
}

/*
 * @routine E0:AF59 TitleMemoryTakePages
 * WHAT IT DOES: Takes a run of free pages for the running thread.
 * HOW: Looks from the first free page on for enough free ones in a row. The highest page ever used is kept.
 * If the run begins at the first free page, the next free one behind it is looked for; else the run begins
 * after the last used page that was met. The pages get the numbers of pages left, down to 1, and the thread's
 * number.
 * WAITS: no.
 * Entry: how many pages, in the low byte. Exit: the address in bank 7F, or 0 if there is no such run.
 */
u16 TitleMemoryTakePages(u16 a)
{
    u8 pages = LO(a), owner = TitleThreadSelf().a, need = pages, left, last;
    u16 page = rd16(title_page_first_free), begin = page, first;

    left = (u8)(0 - rd8(title_page_first_free));
    for (;;) {
        if (rd8(PAGES_LEFT + page) == 0) {
            need--;
            if (need == 0) {
                break;
            }
        } else {
            need = pages;
            begin = page;
        }
        page = (u16)(page + 1);
        left--;
        if (left == 0) {
            return 0;
        }
    }

    last = (u8)(0 - left);
    if (last > rd8(title_page_highest)) {
        wr8(title_page_highest, last);
    }
    if (begin == rd16(title_page_first_free)) {
        first = (u16)(begin + pages);
        while (rd8(PAGES_LEFT + first) != 0) {
            first = (u16)(first + 1);
            left--;
            if (left == 0) {
                first = 0;
                break;
            }
        }
        wr16(title_page_first_free, first);
    } else {
        begin = (u16)(begin + 1);
    }

    page = begin;
    left = pages;
    do {
        wr8(PAGES_LEFT + page, left);
        wr8(PAGE_OWNERS + page, owner);
        page = (u16)(page + 1);
        left--;
    } while (left != 0);
    return (u16)(begin << PAGE_SHIFT);
}

/*
 * @routine E0:B00F TitleMemoryGivePages
 * WHAT IT DOES: Gives back a block of memory.
 * HOW: Frees its pages by the number that stands at the first one. If the address lies inside a block, only
 * the pages from there on are freed and the numbers of the pages before are lowered to fit. Address 0, an
 * address inside a page and a free page are passed over. A page before the first free one becomes that.
 * WAITS: no.
 * Entry: the address in bank 7F. Exit: nothing.
 */
void TitleMemoryGivePages(u16 address)
{
    u16 page;
    u8 number, freed, left;

    if (address == 0 || (address & (PAGE_BYTES - 1)) != 0) {
        return;
    }
    number = (u8)(address >> PAGE_SHIFT);
    freed = rd8(PAGES_LEFT + number);
    if (freed == 0) {
        return;
    }
    left = rd8(PAGES_LEFT + number);
    page = number;
    do {
        wr8(PAGES_LEFT + page, 0);
        wr8(PAGE_OWNERS + page, 0);
        page = (u16)(page + 1);
        left--;
    } while (left != 0);

    page = number;
    for (;;) {
        page = (u16)(page - 1);
        left = rd8(PAGES_LEFT + page);
        if (left <= freed) {
            break;
        }
        wr8(PAGES_LEFT + page, (u8)(left - freed));
    }
    if (number < rd8(title_page_first_free)) {
        wr8(title_page_first_free, number);
    }
}

/*
 * @routine E0:B081 TitleMemoryTake
 * WHAT IT DOES: Takes memory for the running thread, as it is.
 * HOW: Turns the bytes into pages, rounded up.
 * WAITS: no.
 * Entry: how many bytes. Exit: the address in bank 7F, or 0 if there is no room.
 */
u16 TitleMemoryTake(u16 bytes)
{
    return TitleMemoryTakePages((u16)((u16)(bytes + PAGE_BYTES - 1) >> PAGE_SHIFT));
}

/*
 * @routine E0:B0A1 TitleMemoryTakeFilled
 * WHAT IT DOES: Takes memory for the running thread and fills it.
 * HOW: Fills as many bytes as were asked for. If there was no room it fills from address 0 all the same.
 * WAITS: no.
 * Entry: the byte to fill with, in the low byte of A, and how many bytes. Exit: the address in bank 7F, or 0
 * if there is no room.
 */
u16 TitleMemoryTakeFilled(u16 a, u16 bytes)
{
    u16 address = TitleMemoryTake(bytes);

    TitleMemoryFill(LO(a), address, bytes);
    return address;
}

/*
 * @routine E0:B0D6 TitleMemoryGive
 * WHAT IT DOES: Gives back memory.
 * HOW: TitleMemoryGivePages does it.
 * WAITS: no.
 * Entry: the address in bank 7F. Exit: nothing.
 */
void TitleMemoryGive(u16 address)
{
    TitleMemoryGivePages(address);
}

/*
 * @routine E0:B0E8 TitleMemoryGiveThread
 * WHAT IT DOES: Gives back all memory of a thread that has ended.
 * HOW: Goes through the table of owners from its end and frees each of its pages. The lowest one becomes the
 * first free page if it lies before that.
 * WAITS: no.
 * Entry: the thread's number in the low byte; X is not used. Exit: nothing.
 */
void TitleMemoryGiveThread(u16 a, u16 x)
{
    u8 owner = LO(a);
    u16 page = PAGES, lowest = PAGES;

    (void)x;
    do {
        page--;
        if (rd8(PAGE_OWNERS + page) == owner) {
            wr8(PAGES_LEFT + page, 0);
            wr8(PAGE_OWNERS + page, 0);
            lowest = page;
        }
    } while (page != 0);
    if (lowest != PAGES && LO(lowest) < rd8(title_page_first_free)) {
        wr8(title_page_first_free, LO(lowest));
    }
}
