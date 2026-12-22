/* Who holds which part of video memory in the title program: one byte for each of its 32 blocks of 2 KB. */
#include "som.h"

enum { BLOCKS = 32, NO_ROOM = 0xFF };

/*
 * @routine E0:D5C4 TitleVramInit
 * WHAT IT DOES: Makes the map of video memory, all of it free.
 * HOW: Takes 32 bytes filled with 0 and keeps their address.
 * WAITS: no.
 * Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
 */
void TitleVramInit(u16 a)
{
    u16 map = TitleMemoryTakeFilled(W(HI(a), 0), BLOCKS);

    wr16(title_vram_owners, map);
}

/*
 * @routine E0:D5DE TitleVramFreeMap
 * WHAT IT DOES: Gives back the memory of the map.
 * HOW: Hands its address to the memory routine. Nothing in the program calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleVramFreeMap(void)
{
    TitleMemoryGive(rd16(title_vram_owners));
}

/*
 * @routine E0:D5F3 TitleVramTake
 * WHAT IT DOES: Takes a run of free blocks of video memory for an owner.
 * HOW: The owner's high four bits say at which blocks the run may start: every first, second, fourth or
 * eighth. As many starts are tried as fit in 32 blocks; the run itself is not kept from going past the
 * map's end. All of its blocks get the owner's mark. High bits of 0 would never end, a count of 0 stands
 * for 256.
 * WAITS: no.
 * Entry: how many blocks in the low byte, the owner's mark in the high one. Exit: the first block, or $FF
 * if there is no room.
 */
u8 TitleVramTake(u16 a)
{
    u8 count = LO(a), owner = HI(a), step = owner >> 4, tries = BLOCKS, bit;
    u16 block;

    for (bit = step; (bit & 1) == 0; bit >>= 1) {
        tries >>= 1;
    }
    block = rd16(title_vram_owners);
    do {
        if (rd8(title_record_head + block) == 0) {
            u16 first = block;
            u8 left = (u8)(count - 1);

            while (left != 0) {
                block = (u16)(block + 1);
                if (rd8(title_record_head + block) != 0) {
                    break;
                }
                left--;
            }
            block = first;
            if (left == 0) {
                left = count;
                do {
                    wr8(title_record_head + block, owner);
                    block = (u16)(block + 1);
                    left--;
                } while (left != 0);
                return LO(first - rd16(title_vram_owners));
            }
        }
        block = (u16)(block + step);
        tries--;
    } while (tries != 0);
    return NO_ROOM;
}

/*
 * @routine E0:D678 TitleVramGive
 * WHAT IT DOES: Gives back all video memory of the owner that holds a block.
 * HOW: Reads the block's mark and clears every block with the same one.
 * WAITS: no.
 * Entry: the block in the low byte. Exit: A, of which only the high byte means anything: that of the block's
 * address in the map.
 */
u16 TitleVramGive(u16 a)
{
    u16 at = (u16)(LO(a) + rd16(title_vram_owners));
    u8 owner = rd8(title_record_head + at);
    u16 block = rd16(title_vram_owners);
    int i;

    for (i = 0; i < BLOCKS; i++) {
        if (owner == rd8(title_record_head + block)) {
            wr8(title_record_head + block, 0);
        }
        block = (u16)(block + 1);
    }
    return at & 0xFF00;
}

/*
 * @routine E0:D6B3 TitleVramOwner
 * WHAT IT DOES: Tells who holds a place in video memory.
 * HOW: The high six bits of a word address are the block's number.
 * WAITS: no.
 * Entry: a word address in video memory. Exit: the owner's mark in the low byte, the next block's in the
 * high.
 */
u16 TitleVramOwner(u16 address)
{
    u16 block = address >> 10;

    return rd16(title_record_head + (u16)(block + rd16(title_vram_owners)));
}
