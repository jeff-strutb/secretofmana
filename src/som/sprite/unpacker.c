/* The unpacker of the cartridge's packed data, and the way into the title program. */
#include "som.h"

/*
 * @routine C1:4C30 BootUnpack
 * WHAT IT DOES: Unpacks a block of data into work RAM.
 * HOW: The block's first byte, 0 to 5, tells how the codes are cut; the second is skipped; then
 * comes the length, high byte first. A code below $80 is followed by that many bytes and one
 * more, to be copied as they are. A code from $80 on repeats bytes that were unpacked before:
 * its low bits (the mask at C1:4C00) and the next byte tell how far back, less one, and the
 * bits above them how many, less three. The original copies its loop into the stack, puts both
 * banks into the block moves there and the first byte into a branch over the shifts. It
 * compares with the end only before each code, so the last one may write past it, and it reads
 * one byte more than it needs.
 * WAITS: no.
 * Entry: the packed block's bank in A's low byte and the destination's in the high one, the
 * block's address, the destination's. Exit: nothing.
 */
void BootUnpack(u16 banks, u16 packed, u16 to)
{
    enum { HEAD_SIZE = 4, REPEAT = 0x80, SHORTEST_REPEAT = 3 };
    u8 from_bank = LO(banks);
    u8 to_bank = HI(banks);
    u32 head = AT(from_bank, packed);
    u16 length = rd16(head + 2);
    u16 end = (u16)(W(LO(length), HI(length)) + to);
    u8 shift = (u8)(5 - rd8(head));
    u8 mask = rd8(unpack_masks + rd8(head));
    u8 code;
    u16 count, back;

    packed = (u16)(packed + HEAD_SIZE);
    for (;;) {
        code = rd8(AT(from_bank, packed));
        packed = (u16)(packed + 1);
        if (to >= end) {
            return;
        }
        if ((code & REPEAT) == 0) {
            count = (u16)(code + 1);
            move_up(AT(to_bank, to), AT(from_bank, packed), count);
            packed = (u16)(packed + count);
        } else {
            code &= 0x7F;
            back = (u16)(W(code & mask, rd8(AT(from_bank, packed))) + 1);
            packed = (u16)(packed + 1);
            count = (u16)((code >> shift) + SHORTEST_REPEAT);
            move_up(AT(to_bank, to), AT(to_bank, to - back), count);
        }
        to = (u16)(to + count);
    }
}

/*
 * @routine C1:4CE5 BootTitleFirst
 * WHAT IT DOES: Brings in the title program and starts it at its first entry.
 * HOW: Starts the stack afresh, unpacks the program and jumps into it.
 * WAITS: as the title program does.
 * Entry: nothing. Exit: does not come back.
 */
void BootTitleFirst(void)
{
    stack_switch(0x01FF);
    BootTitleUnpack();
    TitleProgramIntro();
}

/*
 * @routine C1:4CFA BootTitleSecond
 * WHAT IT DOES: Brings in the title program and starts it at its second entry.
 * HOW: As BootTitleFirst.
 * WAITS: as the title program does.
 * Entry: nothing. Exit: does not come back.
 */
void BootTitleSecond(void)
{
    stack_switch(0x01FF);
    BootTitleUnpack();
    TitleProgramSky();
}

/*
 * @routine C1:4D0F BootTitleUnpack
 * WHAT IT DOES: Turns the screen and the interrupts off and unpacks the title program.
 * HOW: Both interrupts' places in work RAM get an RTI, the 14 registers from $4200 are cleared
 * and the port at $4201 is set back to $FF. The program goes from C7:7C00 to $7E:8000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BootTitleUnpack(void)
{
    enum { PROGRAM = 0xC77C00, RUNS_AT = 0x7E8000, RETURN_FROM_INTERRUPT = 0x40, REGISTERS = 14 };
    u16 i;

    wr8(NMITIMEN, 0);
    wr8(INIDISP, 0x80);
    wr8(line_interrupt_jump, RETURN_FROM_INTERRUPT);
    wr8(vertical_blank_jump, RETURN_FROM_INTERRUPT);
    for (i = 0; i < REGISTERS; i++) {
        wr8(NMITIMEN + i, 0);
    }
    wr8(WRIO, 0xFF);
    BootUnpack(W(BANK(RUNS_AT), BANK(PROGRAM)), PTR(PROGRAM), PTR(RUNS_AT));
}
