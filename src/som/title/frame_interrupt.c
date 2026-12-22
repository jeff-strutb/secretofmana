/* The title program's interrupt, once a frame: transfers, timers, controllers, and the change of threads. */
#include "som.h"

enum { NMI_ON = 0x80, IRQ_BY_LINE = 0x20, IN_BLANK = 0x80, IRQ_LINE = 0xC0 };

/*
 * @routine E0:A1E2 TitleInterruptStart
 * WHAT IT DOES: Switches the program's interrupt on.
 * HOW: The interrupt comes at line 192, before the vertical blank, and jumps through $0104 to E0:A266 at
 * its place in work RAM; the one of the vertical blank finds a bare return at $0100. title_interrupt_wanted counts how
 * often the interrupt was asked for. It begins right at the start of a vertical blank.
 * WAITS: for the end of a vertical blank and the start of the next.
 * Entry: nothing. Exit: nothing.
 */
void TitleInterruptStart(void)
{
    enum { JUMP_LONG = 0x5C, RETURN = 0x40, INTERRUPT_AT = 0xA266, INTERRUPT_BANK = 0x7E };
    u8 enabled;

    wr16(VTIMEL, IRQ_LINE);
    wr8(line_interrupt_jump, JUMP_LONG);
    wr8(line_interrupt_jump + 1, LO(INTERRUPT_AT));
    wr8(line_interrupt_jump + 2, HI(INTERRUPT_AT));
    wr8(line_interrupt_jump + 3, INTERRUPT_BANK);
    wr8(vertical_blank_jump, RETURN);
    (void)inc8(title_interrupt_wanted);
    (void)rd8(TIMEUP);
    (void)rd8(RDNMI);
    while ((rd8(HVBJOY) & IN_BLANK) != 0) {
    }
    while ((rd8(HVBJOY) & IN_BLANK) == 0) {
    }
    enabled = rd8(title_nmitimen) | IRQ_BY_LINE;
    wr8(title_nmitimen, enabled);
    wr8(NMITIMEN, enabled);
}

/*
 * @routine E0:A241 TitleInterruptStop
 * WHAT IT DOES: Switches the program's interrupt off, if nobody else wants it.
 * HOW: Counts title_interrupt_wanted down; at 0 the interrupt by line is taken out of NMITIMEN.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleInterruptStop(void)
{
    u8 enabled;

    if (rd8(title_interrupt_wanted) != 0 && dec8(title_interrupt_wanted) != 0) {
        return;
    }
    enabled = (u8)(rd8(title_nmitimen) & ~IRQ_BY_LINE);
    wr8(title_nmitimen, enabled);
    wr8(NMITIMEN, enabled);
}

/*
 * @routine E0:A266 TitleInterrupt
 * WHAT IT DOES: The program's work of each frame, and the change to another thread.
 * HOW: Comes at line 192. Before the vertical blank it has the sprites' buffer and the queue of transfers
 * made ready, counts the registers to be written, each of which costs the transfers two lines, and counts
 * timers down. In the blank come the transfers, the registers and the small copies, and after them what
 * tidies up: records given back, the timers that are left, the controllers, and what a thread that has
 * ended still holds. The interrupt of the blank is
 * let through meanwhile, only so that its flag can be read. At last the running thread gives way; when it
 * has its turn again and a message woke it, the message is put back at the head of its list.
 * WAITS: for the start of the vertical blank, and for the thread's next turn.
 * Entry: nothing. Exit: nothing.
 */
void TitleInterrupt(void)
{
    struct r_a16_x16 woken;
    u8 enabled, lines;
    u16 x;

    if (rd8(title_interrupt_wanted) == 0) {
        return;
    }
    (void)rd8(TIMEUP);
    enabled = rd8(title_nmitimen) | NMI_ON;
    wr8(title_nmitimen, enabled);
    wr8(NMITIMEN, enabled);
    TitleSpriteSend();
    TitleTransferSend();
    lines = TitleRegisterCount();
    TitleTimerCountEarly();
    while ((rd8(RDNMI) & IN_BLANK) == 0) {
    }
    (void)rd8(RDNMI);

    x = TitleTransferRunQueue((u8)(lines << 1));
    (void)TitleRegisterWrite(x);
    x = TitleCopyRunAll();
    x = TitleTransferClearSent(x);
    x = TitleRegisterKeep(x);
    x = TitleTimerCountRest(x);
    x = TitlePadReadAll(x);
    TitleThreadBury(x);

    (void)rd8(RDNMI);
    (void)rd8(TIMEUP);
    enabled = (u8)(rd8(title_nmitimen) & ~NMI_ON);
    wr8(title_nmitimen, enabled);
    wr8(NMITIMEN, enabled);

    woken = TitleThreadGiveWay();
    if (woken.x != 0) {
        u8 thread = TitleThreadSelf().a;

        TitleMessageSendFirst(W(HI(woken.a), thread), woken.x);
    }
}
