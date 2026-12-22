/* Spell effects: the work RAM they share out among themselves.
 *
 * The memory at $7E:8200 is dealt in blocks of 64 bytes, up to 240 of them. A map with one
 * byte a block tells how many blocks of the same piece follow, counting the block itself, so
 * a piece of three blocks reads 3, 2, 1; 0 is a free block.
 */
#include "som.h"

enum { POOL = 0x8200, BLOCK_SHIFT = 6, BLOCK_SIZE = 1 << BLOCK_SHIFT, BLOCKS = 0xF0 };

/*
 * @routine C1:3BD3 EffectMemoryOpen
 * WHAT IT DOES: Starts the sharing out of work RAM afresh for a spell effect.
 * HOW: Clears the front of the memory, where the effects' variables and the map itself lie,
 * and takes it as the first piece. Then takes $125F bytes from block $38 on, $7E:9000 to
 * $7E:A27F, so that nobody gets them, and sets the first free block back to where it was.
 * WAITS: no.
 * Entry: how many bytes the variables take. Exit: nothing.
 */
void EffectMemoryOpen(u16 bytes)
{
    enum { KEPT_BLOCK = 0x38, KEPT_BYTES = 0x125F };
    u16 first_free;

    EffectMemoryFill(0, POOL, bytes);
    (void)EffectMemoryTake(bytes);
    first_free = rd16(effect_block_first);
    wr16(effect_block_first, KEPT_BLOCK);
    (void)EffectMemoryTake(KEPT_BYTES);
    wr16(effect_block_first, first_free);
}

/*
 * @routine C1:3C04 EffectMemoryFindBlocks
 * WHAT IT DOES: Finds so many free blocks in a row, marks them as taken and hands back their
 * address.
 * HOW: Goes through the map from the first free block on and starts counting again behind
 * every taken one. Notes the highest block ever looked at. If the piece begins at the first
 * free block, that moves on to the next free one behind the piece, or to 0 if there is none.
 * The first free block is trusted to be free: were it taken, a piece found right behind it
 * would be put on top of it.
 * WAITS: no.
 * Entry: how many blocks, in the low byte. Exit: the address, or 0 if there is no room.
 */
u16 EffectMemoryFindBlocks(u16 wanted)
{
    u8 blocks = LO(wanted);
    u8 needed = blocks;
    u16 block = rd16(effect_block_first);
    u16 start = block;
    u8 left = LO(BLOCKS - rd8(effect_block_first));
    u8 used, follow;
    u16 next;

    for (;;) {
        if (rd8(effect_blocks + block) != 0) {
            needed = blocks;
            start = block;
        } else {
            needed--;
            if (needed == 0) {
                break;
            }
        }
        block++;
        left--;
        if (left == 0) {
            return 0;
        }
    }

    used = LO(BLOCKS - left);
    if (used > rd8(effect_blocks_most)) {
        wr8(effect_blocks_most, used);
    }

    if (start == rd16(effect_block_first)) {
        next = (u16)(start + blocks);
        while (rd8(effect_blocks + next) != 0) {
            next++;
            left--;
            if (left == 0) {
                next = 0;
                break;
            }
        }
        wr16(effect_block_first, next);
    } else {
        start++;                                /* it was the taken block in front */
    }

    block = start;
    follow = blocks;
    do {
        wr8(effect_blocks + block, follow);
        wr8(effect_blocks_taken + block, 1);
        block++;
        follow--;
    } while (follow != 0);
    return (u16)((start << BLOCK_SHIFT) + POOL);
}

/*
 * @routine C1:3CB8 EffectMemoryFreeBlocks
 * WHAT IT DOES: Marks the blocks of a piece of memory as free again.
 * HOW: An address that is 0, or not that of a block, or whose block is free, is let be. The
 * map tells how many blocks to clear. If the address lay inside a piece, the counts of the
 * blocks in front of it are made smaller by what was cut off. The first free block moves down
 * if this one lies lower.
 * WAITS: no.
 * Entry: the address. Exit: nothing.
 */
void EffectMemoryFreeBlocks(u16 memory)
{
    u16 offset = (u16)(memory - POOL);
    u16 block, at;
    u8 size, left, follow;

    if (memory == 0 || (offset & (BLOCK_SIZE - 1)) != 0) {
        return;
    }
    block = LO(offset >> BLOCK_SHIFT);
    size = rd8(effect_blocks + block);
    if (size == 0) {
        return;
    }
    left = rd8(effect_blocks + block);
    at = block;
    do {
        wr8(effect_blocks + at, 0);
        wr8(effect_blocks_taken + at, 0);
        at++;
        left--;
    } while (left != 0);

    at = (u16)(block - 1);
    follow = rd8(effect_blocks + at);
    while (follow > size) {
        wr8(effect_blocks + at, (u8)(follow - size));
        at--;
        follow = rd8(effect_blocks + at);
    }
    if (LO(block) < rd8(effect_block_first)) {
        wr8(effect_block_first, LO(block));
    }
}

/*
 * @routine C1:3D29 EffectMemoryTake
 * WHAT IT DOES: Takes a piece of work RAM as it is.
 * HOW: Rounds the length up to blocks of 64 bytes.
 * WAITS: no.
 * Entry: how many bytes. Exit: the address in bank $7E, or 0 if there is no room.
 */
u16 EffectMemoryTake(u16 bytes)
{
    return EffectMemoryFindBlocks((u16)(bytes + BLOCK_SIZE - 1) >> BLOCK_SHIFT);
}

/*
 * @routine C1:3D48 EffectMemoryTakeFilled
 * WHAT IT DOES: Takes a piece of work RAM and fills it with one value.
 * HOW: Original bug: if there is no room the address is 0, and the start of work RAM is
 * filled.
 * WAITS: no.
 * Entry: the value in the low byte; how many bytes. Exit: the address in bank $7E.
 */
u16 EffectMemoryTakeFilled(u16 value, u16 bytes)
{
    u16 memory = EffectMemoryTake(bytes);

    EffectMemoryFill(LO(value), memory, bytes);
    return memory;
}

/*
 * @routine C1:3D7D EffectMemoryGive
 * WHAT IT DOES: Gives a piece of work RAM back.
 * HOW: Hands the address on.
 * WAITS: no.
 * Entry: the address, or 0 for none. Exit: nothing.
 */
void EffectMemoryGive(u16 memory)
{
    EffectMemoryFreeBlocks(memory);
}
