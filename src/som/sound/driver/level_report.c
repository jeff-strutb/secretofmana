/*
 * level_report.c: the voices' levels for the S-CPU to show.
 */
#include "driver.h"

/*
 * @routine SPC:138E ReportLevels
 * WHAT IT DOES: Puts the levels of four voices in the ports, voices 0 to 3 and 4 to 7 in
 * turn.
 * HOW: A voice's volumes from zVoiceLevels times its output from the DSP. The left goes
 * to bits 4 to 6 and the right to bits 0 to 2; bit 7 marks the second four. All four are
 * worked out in zTemp first and then written together.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept; the ports.
 */
void ReportLevels(void)
{
    u8 from = zVoiceLevels;
    u8 output, level, at;

    wr8(zTemp + 5, zTemp);
    wr8(zWork2, 0);
    if (rd8(zFlags) & FLAG_REPORT_HALF) {
        wr8(zVoiceBit, DSP_OUTPUT + 4 * 0x10);
        from += 8;
        set_bits(zWork2, 0x80);
    } else {
        wr8(zVoiceBit, DSP_OUTPUT);
    }
    wr8(zTemp + 6, from);
    wr8(zWork, from + 8);
    do {
        from = rd8(zTemp + 6);
        copy8(DSP_ADDRESS, zVoiceBit);
        output = rd8(DSP_DATA);
        wr8(zTemp + 4, scale(rd8(from), output) & 0x70);
        level = scale(rd8(from + 1), output);
        wr8(zTemp + 6, from + 2);
        at = rd8(zTemp + 5);
        level = level >> 4 & 0x07;
        level |= rd8(zTemp + 4);
        level |= rd8(zWork2);
        wr8(at, level);
        wr8(zTemp + 5, at + 1);
        wr8(zVoiceBit, rd8(zVoiceBit) + 0x10);
        from = rd8(zWork);
    } while (from != rd8(zTemp + 6));
    wr16(PORT0, rd16(zTemp));
    wr16(PORT2, rd16(zTemp + 2));
    flip_bits(zFlags, FLAG_REPORT_HALF);
}
