/* Two tiles of the text's letters that look different for about a second. */
#include "som.h"

enum { TO_VRAM_WORDS = 0x1801, ONE_TILE = 16, CHANNEL_7 = 0x80 };

/*
 * @routine C2:CFB8 ScreenSwapLetters
 * WHAT IT DOES: Shows two of the third layer's tiles with other pictures for 64 frames.
 * HOW: Puts the other pictures into the video memory, counts 64 vertical blanks and puts the usual ones
 * back.
 * WAITS: for 66 vertical blanks, each until the interrupt has cleared bit 1 of $EC.
 * Entry: nothing. Exit: a word whose high byte is $80.
 */
u16 ScreenSwapLetters(void)
{
    (void)ScreenSendLetters(1);
    for (int frames = 64; frames != 0; frames--) {
        ScreenWaitBlank();
    }
    return ScreenSendLetters(0);
}

/*
 * @routine C2:CFD5 ScreenWaitBlank
 * WHAT IT DOES: Waits for the next vertical blank.
 * HOW: Sets bit 1 of $EC, which the interrupt clears.
 * WAITS: until the interrupt has cleared bit 1 of $EC.
 * Entry: nothing. Exit: nothing.
 */
void ScreenWaitBlank(void)
{
    enum { ASKED = 2 };

    wr8(blank_wanted, ASKED);
    while (rd8(blank_wanted) & ASKED) {
    }
}

/*
 * @routine C2:CFE0 ScreenSendLetters
 * WHAT IT DOES: Sends one of two sets of pictures for tiles $17 and $28 of the third layer.
 * HOW: 16 bytes each through channel 7 in the vertical blank: with bit 0 of the parameter two tiles that
 * follow each other at C2:D057, else the usual ones from D2:7FF0 and D2:8100.
 * WAITS: until the interrupt has cleared bit 1 of $EC.
 * Entry: which set. Exit: a word whose high byte is $80.
 */
u16 ScreenSendLetters(u8 others)
{
    enum { FIRST_TILE = 0x40B8, SECOND_TILE = 0x4140 };
    enum { LAST_VALUE = 0x8080 };

    ScreenWaitBlank();
    wr8(VMAIN, 0x80);
    wr16(DMAP7, TO_VRAM_WORDS);
    wr16(VMADDL, FIRST_TILE);
    if (!(others & 1)) {
        wr16(A1T7L, 0x7FF0);
        wr8(A1B7, 0xD2);
        wr16(DAS7L, ONE_TILE);
        wr8(MDMAEN, CHANNEL_7);
        wr16(VMADDL, SECOND_TILE);
        wr16(A1T7L, 0x8100);
        wr16(DAS7L, ONE_TILE);
        wr8(MDMAEN, CHANNEL_7);
        return LAST_VALUE;
    }
    wr16(A1T7L, 0xD057);
    wr8(A1B7, 0x02);
    wr16(DAS7L, ONE_TILE);
    wr8(MDMAEN, CHANNEL_7);
    wr16(VMADDL, SECOND_TILE);
    wr16(DAS7L, ONE_TILE);
    wr8(MDMAEN, CHANNEL_7);
    return LAST_VALUE;
}
