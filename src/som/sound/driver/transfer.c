/*
 * transfer.c: taking songs, samples and tables from the S-CPU while the
 * driver runs.
 *
 * The S-CPU sends blocks. A block opens with a kind in port 1 and an address
 * in ports 2 and 3, and each step after it brings one to three bytes. Port 0
 * counts the steps, never 0, and the driver answers each with the same count.
 * 0 in port 0 ends a block and opens the next; the kind 0 ends the transfer.
 */
#include "driver.h"

enum { KIND_BITS = 0x07 };

/* Waits until the S-CPU has gone on from a count; the new one. */
static u8 wait_step(u8 count)
{
    while (rd8(PORT0) == count)
        ;
    return rd8(PORT0);
}

/* A byte from a port to where the block has got. */
static void take(u16 port, u8 offset)
{
    u8 value = rd8(port);

    wr8((u16)(rd16(zPointer) + offset), value);
}

/*
 * @routine SPC:11EA ReceiveTransfer
 * WHAT IT DOES: Command $FE, and part of starting a song: takes blocks of data from the
 * S-CPU into memory.
 * HOW: The kind's low three bits, answered in port 1, pick from TransferModes: 1 to 3
 * for that many bytes a step, 7 for moves within memory, the rest skip; 0 ends the
 * transfer. The kind's routine is entered by RET once the S-CPU has moved on, and jumps
 * back here for the next block. No address is refused, the driver's own neither. The
 * whole kind stays in zParam, where PlaySong looks at bit 3.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count last seen in port 0. Exit: nothing kept.
 */
void ReceiveTransfer(u8 count)
{
    for (;;) {
        u8 kind = rd8(PORT1);

        wr8(zParam, kind);
        kind &= KIND_BITS;
        wr8(PORT1, kind);
        if (kind == 0) {
            wr8(PORT0, count);
            return;
        }
        wr16(zPointer, rd16(PORT2));
        (void)rd16_high_first(TransferModes + 2 * kind);
        count = rd8(PORT0);
        wr8(PORT0, count);
        count = wait_step(count);
        switch (kind) {
        case 1: ReceiveBytes(&count); break;
        case 2: ReceiveWords(&count); break;
        case 3: ReceiveTriples(&count); break;
        case 7: MoveBlocks(&count); break;
        default: SkipTransfer(&count); break;
        }
    }
}

/*
 * @routine SPC:1214 ReceiveTriples
 * WHAT IT DOES: Takes a block of three bytes a step: samples.
 * HOW: Ports 1 to 3 go to zPointer on; the answer goes out after the first is safe,
 * since the S-CPU writes port 1 first in its next step.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step, Y 0, zPointer the address. Exit: to
 * ReceiveTransfer for the next block, X 0, the last count.
 */
void ReceiveTriples(u8 *count)
{
    do {
        take(PORT1, 0);
        wr8(PORT0, *count);
        take(PORT2, 1);
        take(PORT3, 2);
        {
            u16 sum = (u16)(rd8(zPointer) + 3);

            wr8(zPointer, low_byte(sum));
            wr8(zPointer + 1, rd8(zPointer + 1) + high_byte(sum));
        }
        *count = wait_step(*count);
    } while (*count != 0);
}

/*
 * @routine SPC:1237 ReceiveWords
 * WHAT IT DOES: Takes a block of two bytes a step: the song and its tables.
 * HOW: Ports 2 and 3 go to zPointer on; the answer goes out after the first is safe.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step, Y 0, zPointer the address. Exit: to
 * ReceiveTransfer for the next block, X 0, the last count.
 */
void ReceiveWords(u8 *count)
{
    do {
        take(PORT2, 0);
        wr8(PORT0, *count);
        take(PORT3, 1);
        (void)increase16(zPointer);
        (void)increase16(zPointer);
        *count = wait_step(*count);
    } while (*count != 0);
}

/*
 * @routine SPC:1251 ReceiveBytes
 * WHAT IT DOES: Takes a block of one byte a step.
 * HOW: Port 3 goes to zPointer; the answer goes out before the port is read.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step, Y 0, zPointer the address. Exit: to
 * ReceiveTransfer for the next block, X 0, the last count.
 */
void ReceiveBytes(u8 *count)
{
    do {
        wr8(PORT0, *count);
        take(PORT3, 0);
        (void)increase16(zPointer);
        *count = wait_step(*count);
    } while (*count != 0);
}

/*
 * @routine SPC:1263 SkipTransfer
 * WHAT IT DOES: Lets a block of an unknown kind go by.
 * HOW: Answers every count and keeps nothing.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step. Exit: to ReceiveTransfer for the next block, X
 * 0, the last count.
 */
void SkipTransfer(u8 *count)
{
    do {
        wr8(PORT0, *count);
        *count = wait_step(*count);
    } while (*count != 0);
}

/*
 * @routine SPC:1270 MoveBlocks
 * WHAT IT DOES: Moves data within the sound processor's memory: the S-CPU closes the
 * gaps between samples this way before it sends new ones.
 * HOW: The block's address is the source of the first move. Each move takes a target and
 * a length, a step each, and the step after it brings the next source, or 0 in port 0
 * to end. Bytes go from the lowest up. A length of 0 is 65536.
 * WAITS: for the S-CPU, at every step.
 * Entry: X the count of the first step, zPointer the source. Exit: to ReceiveTransfer
 * for the next block, X 0, the last count.
 */
void MoveBlocks(u8 *count)
{
    for (;;) {
        u8 at = 0;

        wr16(zPointer2, rd16(PORT2));
        wr8(PORT0, *count);
        *count = wait_step(*count);
        wr16(zTemp, rd16(PORT2));
        wr8(PORT0, *count);
        do {
            u8 value = rd8((u16)(rd16(zPointer) + at));

            wr8((u16)(rd16(zPointer2) + at), value);
            if (++at == 0) {
                (void)increase(zPointer + 1);
                (void)increase(zPointer2 + 1);
            }
        } while (decrease16(zTemp) != 0);
        *count = wait_step(*count);
        if (*count == 0)
            return;
        wr16(zPointer, rd16(PORT2));
        wr8(PORT0, *count);
        *count = wait_step(*count);
    }
}
