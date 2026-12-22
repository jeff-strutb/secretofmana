/* The screen registers at the start of the game. */
#include "som.h"

/*
 * @routine C2:B5E7 ScreenResetRegisters
 * WHAT IT DOES: Turns the screen and the interrupts off and clears the screen registers.
 * HOW: Rows of registers are cleared in loops. The one over the windows, $2123 to $212E, runs side by
 * side with $4202 to $420D, the arithmetic, DMA and speed registers. Scrolling registers take two writes
 * each. The matrix is left at 1 to 1, the added colour at black and the colour window at $30.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenResetRegisters(void)
{
    wr8(INIDISP, 0x8F);
    wr8(NMITIMEN, 0);
    wr8(OBSEL, 0);
    wr8(OAMADDL, 0);
    wr8(OAMADDH, 0);
    for (u32 i = 0; i < 8; i++) {
        wr8(BGMODE + i, 0);
    }
    for (u32 i = 0; i < 8; i++) {
        wr8(BG1HOFS + i, 0);
        wr8(BG1HOFS + i, 0);
    }
    wr8(VMAIN, 0x80);
    wr8(VMADDL, 0x80);
    wr8(VMADDH, 0x80);
    wr8(CGADD, 0);
    for (u32 i = 0; i < 12; i++) {
        wr8(W12SEL + i, 0);
        wr8(WRMPYA + i, 0);
    }
    wr8(CGADSUB, 0);
    wr8(SETINI, 0);
    wr8(M7B, 0);
    wr8(M7B, 0);
    wr8(M7C, 0);
    wr8(M7C, 0);
    wr8(M7X, 0);
    wr8(M7X, 0);
    wr8(M7A, 1);
    wr8(M7A, 0);
    wr8(M7D, 1);
    wr8(M7D, 0);
    wr8(CGWSEL, 0x30);
    wr8(COLDATA, 0xE0);
    wr8(WRIO, 0xFF);
}
