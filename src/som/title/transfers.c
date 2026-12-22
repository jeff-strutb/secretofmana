/* The title program's transfers: taking a record, asking for it to be sent, giving it back. */
#include "som.h"

/* A record, 16 bytes, 32 of them from the address in title_transfers. */
#define TRANSFER_MODE     title_record_head
#define TRANSFER_REGISTER (title_record_head + 1)
#define TRANSFER_FROM     (title_record_head + 2)
#define TRANSFER_BANK     (title_record_head + 4)
#define TRANSFER_STEP     (title_record_head + 9) /* for VMAIN; line by line it is the channel's bit */
#define TRANSFER_OWNER    (title_record_head + 13)
#define TRANSFER_KIND     (title_record_head + 15) /* 0 for a free record */
enum { TRANSFERS = 32, TRANSFER_RECORD = 16, KIND_BITS = 0x07, KIND_BY_LINE = 5, QUEUED = 0x80 };

/* The memory all this lives in. */
enum { RECORDS_ROOM = TRANSFERS * TRANSFER_RECORD, QUEUE_ROOM = 0x60, COUNTERS_AT = 0x40, SPARE_ROOM = 0xC0 };

/* Owners 1 to 32 have a counter each of the records they hold. */
enum { COUNTERS = 32, NO_WAIT = 0xFF };

/* DMA channel 0 also makes the transfers in the vertical blank. */
enum { CHANNELS = 8, CHANNEL_0 = 0x01, CHANNEL_REGISTERS = 16 };

/*
 * @routine E0:8F08 TitleTransferInit
 * WHAT IT DOES: Gets the memory for the transfers.
 * HOW: 512 bytes of 0 for the 32 records, and 96 bytes of 0: first the queue, 64 bytes on the owners'
 * counters. Another 192 bytes are taken that nothing uses. The queue is empty.
 * WAITS: no.
 * Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
 */
void TitleTransferInit(u16 a)
{
    u16 queue;

    wr16(title_transfers, TitleMemoryTakeFilled(W(HI(a), 0), RECORDS_ROOM));
    queue = TitleMemoryTakeFilled(0x0000, QUEUE_ROOM);
    wr16(title_transfer_queue, queue);
    wr16(title_transfer_counters, (u16)(queue + COUNTERS_AT));
    wr16(title_transfer_spare, TitleMemoryTake(SPARE_ROOM));
    wr16(title_transfers_queued, 0);
}

/*
 * @routine E0:8F44 TitleTransferFreeAll
 * WHAT IT DOES: Gives back the memory of the transfers.
 * HOW: The three blocks one after the other. Nothing in the program calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleTransferFreeAll(void)
{
    TitleMemoryGive(rd16(title_transfers));
    TitleMemoryGive(rd16(title_transfer_queue));
    TitleMemoryGive(rd16(title_transfer_spare));
}

/*
 * @routine E0:8F65 TitleTransferTakeCounter
 * WHAT IT DOES: Meant to find a free one among the owners' counters and count it up to 1.
 * HOW: It never steps on to the next counter: it reads the first one up to 32 times, and counts it up if
 * it is 0. The original leaves the counter's number, from 1, or 33 for none, in A's low byte. Nothing in
 * the program calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleTransferTakeCounter(void)
{
    u16 counter = rd16(title_transfer_counters);
    int tries;

    for (tries = 0; tries < COUNTERS; tries++) {
        if (rd8(title_record_head + counter) == 0) {
            (void)inc8(title_record_head + counter);
            return;
        }
    }
}

/*
 * @routine E0:8F8F TitleTransferTakeChannel
 * WHAT IT DOES: Finds a DMA channel for a transfer made line by line.
 * HOW: Looks from channel 7 down to channel 0 for one without an owner, writes down the running thread's
 * number as its owner and the channel's bit in the record. If all are in use the record is freed again.
 * WAITS: no.
 * Entry: the record's address in bank 7F. Exit: the same, or 0 if there is no channel.
 */
u16 TitleTransferTakeChannel(u16 transfer)
{
    u16 number; /* the channel's number plus 1 */

    for (number = CHANNELS; number != 0; number--) {
        if (rd8(title_before_channel_owners + number) == 0) {
            wr8(title_before_channel_owners + number, TitleThreadSelf().a);
            wr8(TRANSFER_STEP + transfer, LO(TitleBitOfNumber((u8)(number - 1))));
            return transfer;
        }
    }
    wr8(TRANSFER_KIND + transfer, 0);
    return 0;
}

/* Finds the first free record; false if there is none. */
static bool find_free(u16 *found)
{
    u16 transfer = rd16(title_transfers);
    int i;

    for (i = 0; i < TRANSFERS; i++) {
        if (rd8(TRANSFER_KIND + transfer) == 0) {
            *found = transfer;
            return true;
        }
        transfer = (u16)(transfer + TRANSFER_RECORD);
    }
    return false;
}

/* True for an owner whose records are counted. */
static bool is_counted(u8 owner)
{
    return owner != 0 && owner <= COUNTERS;
}

/*
 * @routine E0:8FC7 TitleTransferTake
 * WHAT IT DOES: Takes a free transfer record and fills in what its kind settles: the DMA mode, the
 * register it goes to and the step of the video memory's address.
 * HOW: Kinds in bits 0 to 2: 1 video memory, 2 colors, 3 work RAM, 4 sprites, 5 line by line, the last
 * with a channel of its own; bit 3 asks for the source's memory to be given back once it is sent. An owner
 * from 1 to 32 has its counter raised. When no record is free it has the queue sent and tries again a
 * frame later; with owner $FF it gives up at once. A table for each of the settings has five entries, one
 * a kind.
 * WAITS: for a free record, a frame at a time, unless the owner is $FF.
 * Entry: the kind and its bits in the low byte, the owner in the high byte. Exit: the record's address in
 * bank 7F, or 0 if there is none.
 */
u16 TitleTransferTake(u16 a)
{
    u8 kind = LO(a), owner = HI(a), index;
    u16 transfer;

    while (!find_free(&transfer)) {
        if (owner == NO_WAIT) {
            return 0;
        }
        TitleTransferSend();
        (void)TitleThreadWait(1);
    }

    wr8(TRANSFER_KIND + transfer, kind);
    wr8(TRANSFER_OWNER + transfer, owner);
    if (is_counted(owner)) {
        u16 counter = (u16)((owner - 1) + rd16(title_transfer_counters));

        (void)inc8(title_record_head + counter);
    }

    index = (u8)((rd8(TRANSFER_KIND + transfer) & KIND_BITS) - 1);
    wr8(TRANSFER_MODE + transfer, rd8(title_transfer_modes + index));
    wr8(TRANSFER_STEP + transfer, rd8(title_transfer_steps + index));
    wr8(TRANSFER_REGISTER + transfer, rd8(title_transfer_registers + index));
    if (rd8(TRANSFER_KIND + transfer) == KIND_BY_LINE) {
        return TitleTransferTakeChannel(transfer);
    }
    return transfer;
}

/*
 * @routine E0:9066 TitleTransferGive
 * WHAT IT DOES: Gives a transfer record back.
 * HOW: Its owner's counter goes down; an original slip makes it 0 from 2 as well as from 1. A transfer
 * line by line is also taken out of the channels in use, its channel loses its owner, and if that is
 * channel 0 the note that has it set up again after each vertical blank is cleared.
 * WAITS: no.
 * Entry: the record's address in bank 7F; 0 does nothing. Exit: nothing.
 */
void TitleTransferGive(u16 transfer)
{
    u8 owner;

    if (transfer == 0) {
        return;
    }
    owner = rd8(TRANSFER_OWNER + transfer);
    if (is_counted(owner)) {
        u16 counter = (u16)((owner - 1) + rd16(title_transfer_counters));
        u8 left = (u8)(rd8(title_record_head + counter) - 1);

        wr8(title_record_head + counter, left <= 1 ? 0 : left);
    }
    if (rd8(TRANSFER_KIND + transfer) == KIND_BY_LINE) {
        u8 others = (u8)~rd8(TRANSFER_STEP + transfer);
        u16 channel;

        wr8(title_line_channels, others & rd8(title_line_channels));
        channel = TitleHighestBit(rd8(TRANSFER_STEP + transfer)) & 7;
        wr8(title_line_channel_owners + channel, 0);
        if (rd8(TRANSFER_STEP + transfer) == CHANNEL_0) {
            wr8(title_line_channel_0, 0);
            wr8(title_line_channel_0 + 1, 0);
        }
    }
    wr8(TRANSFER_KIND + transfer, 0);
}

/*
 * @routine E0:90DA TitleTransferAsk
 * WHAT IT DOES: Asks for a transfer to be made in the next vertical blank, or starts one that goes line by
 * line.
 * HOW: The first kind goes at the end of the queue, its record marked with bit 7, with interrupts off. For
 * the other the channel's registers are written and its bit joins those that are given to the hardware
 * after each vertical blank. One on channel 0 is remembered, for that channel is used in the vertical
 * blank too and has to be set up again.
 * WAITS: no.
 * Entry: the record's address in bank 7F; 0 does nothing. Exit: A, of which only the high byte means
 * anything, and X, as they are left: with X the place in the queue, or the offset of the channel's
 * registers.
 */
struct r_a16_x16 TitleTransferAsk(u16 transfer)
{
    struct r_a16_x16 left = { 0, transfer };
    u16 value;

    if (transfer == 0) {
        return left;
    }
    left.a = W(HI(transfer), HI(transfer));
    value = rd8(TRANSFER_KIND + transfer);
    if (value != KIND_BY_LINE) {
        wr8(TRANSFER_KIND + transfer, LO(value) | QUEUED);
        left.x = (u16)(rd16(title_transfers_queued) * 2);
        left.x = (u16)(left.x + rd16(title_transfer_queue));
        wr16(title_record_head + left.x, transfer);
        (void)inc8(title_transfers_queued);
        return left;
    }

    left.x = (u16)(TitleHighestBit(rd8(TRANSFER_STEP + transfer)) * CHANNEL_REGISTERS);
    wr16(DMAP0 + left.x, rd16(TRANSFER_MODE + transfer));
    wr16(BBAD0 + left.x, rd16(TRANSFER_REGISTER + transfer));
    wr16(A1B0 + left.x, rd16(TRANSFER_BANK + transfer));
    value = rd16(TRANSFER_FROM + transfer);
    wr16(A1T0L + left.x, value);
    left.a = W(HI(value), HI(transfer));
    value = rd8(TRANSFER_STEP + transfer);
    wr8(title_line_channels, LO(value) | rd8(title_line_channels));
    if (rd8(TRANSFER_STEP + transfer) == CHANNEL_0) {
        wr16(title_line_channel_0, transfer);
    }
    return left;
}
