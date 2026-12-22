/* The title program's transfers: sending the queue in the vertical blank. */
#include "som.h"

/* A transfer's record. */
#define TRANSFER_MODE     title_record_head
#define TRANSFER_REGISTER (title_record_head + 1) /* and the low byte of the source */
#define TRANSFER_FROM     (title_record_head + 2)
#define TRANSFER_FROM_MID (title_record_head + 3) /* the source's high byte and its bank */
#define TRANSFER_BYTES    (title_record_head + 5)
#define TRANSFER_STEP     (title_record_head + 9)
#define TRANSFER_TO       (title_record_head + 10)
#define TRANSFER_TO_MID   (title_record_head + 11)
#define TRANSFER_TO_BANK  (title_record_head + 12)
#define TRANSFER_KIND     (title_record_head + 15)
enum { KIND_BITS = 0x07, KIND_VRAM = 1, KIND_COLORS = 2, KIND_WORK_RAM = 3, FREE_SOURCE = 0x08 };

/* The picture's lines from one vertical blank to the next, and what DMA sends while one line passes. */
enum { LAST_LINE = 0x0106, BYTES_A_LINE_SHIFT = 7, IN_BLANK = 0x80 };

/*
 * @routine E0:9164 TitleTransferSend
 * WHAT IT DOES: Has the queue sent: by the interrupt as a rule, at once while the program starts.
 * HOW: With interrupts off. Nothing happens if there are no records or the queue is empty. At the end
 * title_interrupts_let_in is raised for the moment in which interrupts are let in again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleTransferSend(void)
{
    if (rd16(title_transfers) != 0 && rd8(title_transfers_queued) != 0) {
        if (rd8(title_sends_at_once) == 0) {
            TitleTransferRelease();
        } else {
            TitleTransferSendNow();
        }
    }
    (void)inc8(title_interrupts_let_in);
    (void)dec8(title_interrupts_let_in);
}

/*
 * @routine E0:9193 TitleTransferRelease
 * WHAT IT DOES: Lets the next vertical blank send all that is in the queue now.
 * HOW: Copies the number of transfers in the queue to the number to be sent.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleTransferRelease(void)
{
    wr8(title_transfers_to_send, rd8(title_transfers_queued));
}

/*
 * @routine E0:91A2 TitleTransferSendNow
 * WHAT IT DOES: Sends the queue at once, without the interrupt. Meant for the time in which the screen is
 * off.
 * HOW: The number $0107 makes the limit in lines $FFFF, so that no transfer is held back for want of time.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleTransferSendNow(void)
{
    wr16(title_transfers_to_send, rd16(title_transfers_queued));
    (void)TitleTransferClearSent(TitleTransferRunQueue(LAST_LINE + 1));
}

/* The line the picture's beam is at. */
static u16 beam_line(void)
{
    u8 low, high;

    (void)rd8(SLHV);
    low = rd8(OPVCT);
    high = rd8(OPVCT);
    return W(high & 1, low);
}

/* Makes one transfer with DMA channel 0. */
static void send(u16 transfer)
{
    u8 kind;

    wr8(MDMAEN, 0);
    wr8(DMAP0, rd8(TRANSFER_MODE + transfer));
    wr16(BBAD0, rd16(TRANSFER_REGISTER + transfer));
    wr16(A1T0H, rd16(TRANSFER_FROM_MID + transfer));
    wr16(DAS0L, rd16(TRANSFER_BYTES + transfer));
    wr8(VMAIN, rd8(TRANSFER_STEP + transfer));
    kind = rd8(TRANSFER_KIND + transfer) & KIND_BITS;
    if (kind == KIND_VRAM) {
        wr16(VMADDL, rd16(TRANSFER_TO + transfer));
    } else if (kind == KIND_COLORS) {
        wr8(CGADD, rd8(TRANSFER_TO + transfer));
    } else if (kind == KIND_WORK_RAM) {
        wr8(WMADDL, rd8(TRANSFER_TO + transfer));
        wr8(WMADDM, rd8(TRANSFER_TO_MID + transfer));
        wr8(WMADDH, rd8(TRANSFER_TO_BANK + transfer));
    } else {
        wr16(OAMADDL, rd16(TRANSFER_TO + transfer));
    }
    wr8(MDMAEN, 1);
}

/*
 * @routine E0:91B8 TitleTransferRunQueue
 * WHAT IT DOES: Makes the transfers of the queue, as many as the vertical blank has time for.
 * HOW: Transfers line by line are off meanwhile. Before each one it works out on which line it would end,
 * at 128 bytes a line, and stops if that is too late. After each one it looks whether the vertical blank
 * still lasts and all bytes went; if not, that one counts as not sent and is made again next time.
 * title_transfers_to_send is then the number really sent. If the blank ends just after the last one, that one is not
 * counted either, except while the program starts. At the end channel 0 is set up again for its transfer
 * line by line, if it has one, and those transfers are switched on.
 * WAITS: no.
 * Entry: how many lines before the end of the frame it must be done. Exit: the first line that is too
 * late, or the number it was given if there was nothing to send.
 */
u16 TitleTransferRunQueue(u16 lines_kept)
{
    u16 too_late, left, place, by_line;
    bool cut = false;

    if (rd16(title_transfers_to_send) == 0) {
        return lines_kept;
    }
    wr8(HDMAEN, 0);
    too_late = (u16)(LAST_LINE - lines_kept);
    left = rd16(title_transfers_to_send);
    place = rd16(title_transfer_queue);
    do {
        u16 transfer = rd16(title_record_head + place);
        u16 line = beam_line();
        u16 end = (u16)((line << BYTES_A_LINE_SHIFT) + rd16(TRANSFER_BYTES + transfer));

        if (end >> BYTES_A_LINE_SHIFT >= too_late) {
            cut = true;
            break;
        }
        send(transfer);
        place = (u16)(place + 2);
        if ((rd16(HVBJOY) & IN_BLANK) == 0 || rd16(DAS0L) != 0) {
            cut = true;
            break;
        }
        left--;
    } while (left != 0);

    if (cut) {
        wr16(DAS0L, 0);
        wr16(title_transfers_to_send, (u16)(rd16(title_transfers_to_send) - left));
    } else if ((rd8(HVBJOY) & IN_BLANK) == 0 && rd8(title_sends_at_once) == 0) {
        (void)dec8(title_transfers_to_send);
        wr8(MDMAEN, 0);
    }

    by_line = rd16(title_line_channel_0);
    if (by_line != 0) {
        (void)TitleTransferAsk(by_line);
    }
    wr8(HDMAEN, rd8(title_line_channels));
    return too_late;
}

/*
 * @routine E0:92E9 TitleTransferClearSent
 * WHAT IT DOES: Takes the transfers that were sent out of the queue.
 * HOW: Each one's record is given back, and the memory it was sent from too if the record asks for it.
 * What is left in the queue moves to its start.
 * WAITS: no.
 * Entry: X, which is handed back if nothing was sent. Exit: X as the copy routine leaves it.
 */
u16 TitleTransferClearSent(u16 x)
{
    u16 count = rd16(title_transfers_to_send);
    u16 place, from, bytes;

    if (count == 0) {
        return x;
    }
    place = rd16(title_transfer_queue);
    do {
        u16 transfer = rd16(title_record_head + place);

        if ((rd16(TRANSFER_KIND + transfer) & FREE_SOURCE) != 0) {
            TitleMemoryGive(rd16(TRANSFER_FROM + transfer));
            transfer = rd16(title_record_head + place);
        }
        TitleTransferGive(transfer);
        place = (u16)(place + 2);
        count--;
    } while (count != 0);

    from = (u16)(rd16(title_transfers_to_send) * 2) & 0x00FF;
    from = (u16)(from + rd16(title_transfer_queue));
    count = rd16(title_transfers_queued);
    count = (u16)(count - rd16(title_transfers_to_send));
    wr16(title_transfers_queued, count);
    bytes = (u16)(count * 2);
    x = TitleMemoryCopyUp(bytes, from, rd16(title_transfer_queue));
    wr16(title_transfers_to_send, 0);
    return x;
}
