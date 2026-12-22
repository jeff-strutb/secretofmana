/* Spell effects: 16 palettes in work RAM, one for each of the picture hardware's, and what the
 * effects do with their colours.
 *
 * The block is $400 bytes: 16 palettes of 16 colours, and a second set $200 behind the first
 * where the colours are kept that a palette had before. $8000 in a palette's first colour marks
 * it as free: no real colour has that bit.
 */
#include "som.h"

enum { PALETTES = 16, PALETTE_SIZE = 0x20, BLOCK_SIZE = 0x0400, KEPT_COPY = 0x0200 };
enum { FREE = 0x8000, TO_COLOURS = 2 };

/* A transfer record between a palette and its place in the picture hardware's colours. */
static u16 palette_transfer(u16 palette)
{
    u16 record = EffectQueueTakeRecord(TO_COLOURS);
    u16 colour;

    wr16(record_head + 5 + record, PALETTE_SIZE);
    wr16(record_head + 2 + record, palette);
    colour = (u16)(palette - rd16(effect_palettes)) >> 1;
    wr8(record_head + 10 + record, LO(colour));
    wr8(record_head + 4 + record, BANK(record_head));
    return record;
}

/*
 * @routine C1:4161 EffectPalettesOpen
 * WHAT IT DOES: Takes the memory for the palettes and marks all 16 as free.
 * HOW: $400 cleared bytes, then the mark in each palette's first colour.
 * WAITS: no.
 * Entry: nothing. Exit: only A's high byte: that of the address behind the last palette.
 */
u16 EffectPalettesOpen(void)
{
    u16 palette = EffectMemoryTakeFilled(0, BLOCK_SIZE);
    u16 left;

    wr16(effect_palettes, palette);
    for (left = PALETTES; left != 0; left--) {
        wr16(record_head + palette, FREE);
        palette = (u16)(palette + PALETTE_SIZE);
    }
    return palette;
}

/*
 * @routine C1:4190 EffectPalettesClose
 * WHAT IT DOES: Gives the palettes' memory back; nothing calls it.
 * HOW: Hands its address to the routine that frees memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectPalettesClose(void)
{
    EffectMemoryGive(rd16(effect_palettes));
}

/*
 * @routine C1:41A5 EffectPaletteTake
 * WHAT IT DOES: Takes a free palette, among eight from the one given on.
 * HOW: Looks for the mark and clears that colour. It is called with 0 for the layers' eight
 * and with 8 for the sprites'.
 * WAITS: no.
 * Entry: the number to begin at, 0 to 15. Exit: the palette's address, or 0 if none is free.
 */
u16 EffectPaletteTake(u8 number)
{
    u16 palette = (u16)((number & 0x0F) * PALETTE_SIZE + rd16(effect_palettes));
    u16 left;

    for (left = 8; left != 0; left--) {
        if ((rd16(record_head + palette) & FREE) != 0) {
            wr16(record_head + palette, 0);
            return palette;
        }
        palette = (u16)(palette + PALETTE_SIZE);
    }
    return 0;
}

/*
 * @routine C1:41E1 EffectPaletteGive
 * WHAT IT DOES: Frees a palette.
 * HOW: Writes the mark into its first colour.
 * WAITS: no.
 * Entry: the palette's address. Exit: nothing.
 */
void EffectPaletteGive(u16 palette)
{
    wr16(record_head + palette, FREE);
}

/*
 * @routine C1:41F8 EffectPaletteSend
 * WHAT IT DOES: Puts a palette on the list of transfers to the picture hardware.
 * HOW: The first colour is made black. The palette's place in the block gives the number of
 * its first colour. The original also leaves the palette's number in A, which nobody uses.
 * WAITS: with every transfer record taken, until the vertical blank has sent some.
 * Entry: the palette's address. Exit: nothing.
 */
void EffectPaletteSend(u16 palette)
{
    wr16(record_head + palette, 0);
    (void)EffectQueueAdd(palette_transfer(palette));
}

/*
 * @routine C1:4240 EffectPaletteFetch
 * WHAT IT DOES: Has a palette read back from the picture hardware into work RAM.
 * HOW: A transfer record as for sending, turned round: mode $80, and register $213B, where
 * colours are read. The palette's first colour is cleared at once, before the transfer runs.
 * The original also leaves the palette's number in A, which nobody uses.
 * WAITS: with every transfer record taken, until the vertical blank has sent some.
 * Entry: the palette's address. Exit: nothing.
 */
void EffectPaletteFetch(u16 palette)
{
    enum { FROM_REGISTER = 0x80, COLOUR_READ = 0x3B };
    u16 record = palette_transfer(palette);

    wr8(record_head + record, FROM_REGISTER);
    wr8(record_head + 1 + record, COLOUR_READ);
    (void)EffectQueueAdd(record);
    wr8(record_head + palette, 0);
    wr8(record_head + 1 + palette, 0);
}

/*
 * @routine C1:4297 EffectPaletteCopyColours
 * WHAT IT DOES: Copies colours from the ROM into a palette.
 * HOW: A's low byte tells which: the high digit is the first colour to write, the low digit
 * how many less one.
 * WAITS: no.
 * Entry: the colours' bank in A's high byte and which in the low one, the palette, the colours'
 * address. Exit: nothing.
 */
void EffectPaletteCopyColours(u16 bank_and_which, u16 palette, u16 colours)
{
    u32 source = AT(HI(bank_and_which), colours);
    u16 to = (u16)(((bank_and_which & 0x00F0) >> 3) + palette);
    u16 left = (u16)((bank_and_which & 0x000F) + 1);
    u16 i = 0;

    do {
        wr16(record_head + to, rd16(source + i));
        i = (u16)(i + 2);
        to = (u16)(to + 2);
        left--;
    } while (left != 0);
}

/*
 * @routine C1:42E6 EffectPaletteTurnDown
 * WHAT IT DOES: Turns a run of a palette's colours by one place towards the front; nothing
 * calls it.
 * HOW: The first one goes to the end. A run of one colour or fewer is left alone.
 * WAITS: no.
 * Entry: the first colour's number in A's low byte and the last one's in the high one, the
 * palette. Exit: nothing.
 */
void EffectPaletteTurnDown(u16 run, u16 palette)
{
    u16 first = LO(run);
    u16 last = HI(run);
    u16 colour, kept, left;

    if (last <= first) {
        return;
    }
    colour = (u16)(palette + first * 2);
    kept = rd16(record_head + colour);
    for (left = (u16)(last - first); left != 0; left--) {
        wr16(record_head + colour, rd16(record_head + 2 + colour));
        colour = (u16)(colour + 2);
    }
    wr16(record_head + colour, kept);
}

/*
 * @routine C1:433E EffectPaletteTurnUp
 * WHAT IT DOES: Turns a run of a palette's colours by one place towards the end.
 * HOW: The last one goes to the front. A run of one colour or fewer is left alone.
 * WAITS: no.
 * Entry: the first colour's number in A's low byte and the last one's in the high one, the
 * palette. Exit: nothing.
 */
void EffectPaletteTurnUp(u16 run, u16 palette)
{
    u16 first = LO(run);
    u16 last = HI(run);
    u16 colour, kept, left;

    if (last <= first) {
        return;
    }
    colour = (u16)(palette + last * 2);
    kept = rd16(record_head + colour);
    for (left = (u16)(last - first); left != 0; left--) {
        colour = (u16)(colour - 2);
        wr16(record_head + 2 + colour, rd16(record_head + colour));
    }
    wr16(record_head + colour, kept);
}

/*
 * @routine C1:4398 EffectPaletteNumber
 * WHAT IT DOES: Was to tell a palette's number among its eight; nothing calls it.
 * HOW: Takes the block's address from the palette's, given in X, divides by 32 and keeps three
 * bits, all in A. Nothing in memory changes, so the C has only the read of the address.
 * WAITS: no.
 * Entry: nothing. Exit: nothing that anybody reads.
 */
void EffectPaletteNumber(void)
{
    (void)rd16(effect_palettes);
}

/*
 * @routine C1:43B6 EffectPaletteKeep
 * WHAT IT DOES: Keeps a palette's colours, to have them back later.
 * HOW: Copies them $200 up, into the second set.
 * WAITS: no.
 * Entry: the palette's address. Exit: nothing.
 */
void EffectPaletteKeep(u16 palette)
{
    (void)EffectMemoryCopy(PALETTE_SIZE, palette, (u16)(palette + KEPT_COPY));
}

/*
 * @routine C1:43D3 EffectPaletteRestore
 * WHAT IT DOES: Gives a palette the colours back that were kept.
 * HOW: Copies them from $200 up.
 * WAITS: no.
 * Entry: the palette's address. Exit: nothing.
 */
void EffectPaletteRestore(u16 palette)
{
    (void)EffectMemoryCopy(PALETTE_SIZE, (u16)(palette + KEPT_COPY), palette);
}
