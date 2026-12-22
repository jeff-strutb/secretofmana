/* The title program's colors: sixteen palettes in bank 7F, taken and given back one by one. */
#include "som.h"

/*
 * The palettes lie from the address in title_palettes, 16 colors of a word each: 0 to 7 for the layers, 8 to 15
 * for the sprites. A free one has bit 15 set in its first color. Another 512 bytes behind them have room for
 * a second copy of each.
 */
#define PALETTE_FIRST title_record_head
#define PALETTE_NEXT_COLOR (title_record_head + 2)
enum { PALETTES = 16, PALETTE_BYTES = 32, SECOND_COPY = 0x0200, PALETTE_FREE = 0x8000 };

/* A transfer. */
#define TRANSFER_MODE     title_record_head
#define TRANSFER_REGISTER (title_record_head + 1)
#define TRANSFER_FROM     (title_record_head + 2)
#define TRANSFER_BANK     (title_record_head + 4)
#define TRANSFER_BYTES    (title_record_head + 5)
#define TRANSFER_TO       (title_record_head + 10)
enum { TRANSFER_COLORS = 2 };

/*
 * @routine E0:BB67 TitlePaletteInit
 * WHAT IT DOES: Gets the memory for the palettes and marks all sixteen as free.
 * HOW: 1024 bytes of 0; the second half is for copies.
 * WAITS: no.
 * Entry: nothing. Exit: A, of which only the high byte means anything: the address behind the palettes.
 */
u16 TitlePaletteInit(void)
{
    u16 palette = TitleMemoryTakeFilled(0x0000, PALETTES * PALETTE_BYTES + SECOND_COPY);
    int i;

    wr16(title_palettes, palette);
    for (i = 0; i < PALETTES; i++) {
        wr16(PALETTE_FIRST + palette, PALETTE_FREE);
        palette = (u16)(palette + PALETTE_BYTES);
    }
    return palette;
}

/*
 * @routine E0:BB96 TitlePaletteFreeAll
 * WHAT IT DOES: Gives back the memory of the palettes.
 * HOW: Hands its address to the memory routine. Nothing in the program calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitlePaletteFreeAll(void)
{
    TitleMemoryGive(rd16(title_palettes));
}

/*
 * @routine E0:BBAB TitlePaletteTake
 * WHAT IT DOES: Takes a free palette.
 * HOW: Looks at eight of them, from the given one on, for the first with the free mark, and clears that
 * color.
 * WAITS: no.
 * Entry: the first palette to look at: 0 for the layers, 8 for the sprites. Exit: the palette's address in
 * bank 7F, or 0 if none is free.
 */
u16 TitlePaletteTake(u8 first)
{
    u16 palette = (u16)((first & 0x0F) * PALETTE_BYTES + rd16(title_palettes));
    int i;

    for (i = 0; i < 8; i++) {
        if ((rd16(PALETTE_FIRST + palette) & PALETTE_FREE) != 0) {
            wr16(PALETTE_FIRST + palette, 0);
            return palette;
        }
        palette = (u16)(palette + PALETTE_BYTES);
    }
    return 0;
}

/*
 * @routine E0:BBE7 TitlePaletteGive
 * WHAT IT DOES: Gives a palette back.
 * HOW: Sets the free mark in its first color. Nothing in the program calls it.
 * WAITS: no.
 * Entry: the palette's address in bank 7F. Exit: nothing.
 */
void TitlePaletteGive(u16 palette)
{
    wr16(PALETTE_FIRST + palette, PALETTE_FREE);
}

/* Fills a transfer of 32 bytes between a place in memory and the hardware's colors of a palette. Hands back
   the number of the palette's first color. */
static u8 fill_transfer(u16 transfer, u16 palette, u16 from, u8 from_bank)
{
    u8 color;

    wr16(TRANSFER_BYTES + transfer, PALETTE_BYTES);
    wr16(TRANSFER_FROM + transfer, from);
    color = LO((u16)(palette - rd16(title_palettes)) >> 1);
    wr8(TRANSFER_TO + transfer, color);
    wr8(TRANSFER_BANK + transfer, from_bank);
    return color;
}

/*
 * @routine E0:BBFE TitlePaletteSend
 * WHAT IT DOES: Has a palette's colors sent to the hardware in the next vertical blank, and tells its number.
 * HOW: A transfer of the color kind. Half the offset in the table is the number of the first color, and a
 * sixteenth of that the palette's.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: the palette's address in bank 7F. Exit: its number, 0 to 15, in the low byte; the high byte is as
 * the asking for the transfer leaves it.
 */
u16 TitlePaletteSend(u16 palette)
{
    u16 transfer = TitleTransferTake(TRANSFER_COLORS);
    u8 color = fill_transfer(transfer, palette, palette, 0x7F);
    u16 a = TitleTransferAsk(transfer).a;

    return W(HI(a), color >> 4);
}

/*
 * @routine E0:BC43 TitlePaletteFetch
 * WHAT IT DOES: Has a palette's colors read back from the hardware in the next vertical blank.
 * HOW: The same transfer as for sending, turned round: from CGDATAREAD into memory. The first color is set
 * to 0 at once, so the palette counts as taken. The original leaves the palette's number in A. Nothing in
 * the program calls it.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: the palette's address in bank 7F. Exit: nothing.
 */
void TitlePaletteFetch(u16 palette)
{
    enum { INTO_MEMORY = 0x80, CGDATA_READ = 0x3B };
    u16 transfer = TitleTransferTake(TRANSFER_COLORS);

    (void)fill_transfer(transfer, palette, palette, 0x7F);
    wr8(TRANSFER_MODE + transfer, INTO_MEMORY);
    wr8(TRANSFER_REGISTER + transfer, CGDATA_READ);
    (void)TitleTransferAsk(transfer);
    wr8(PALETTE_FIRST + palette, 0);
    wr8(PALETTE_FIRST + 1 + palette, 0);
}

/*
 * @routine E0:BC9A TitlePaletteLoad
 * WHAT IT DOES: Copies some colors into a palette.
 * HOW: The low byte of A says which: the first one in its high four bits, one less than their number in its
 * low four.
 * WAITS: no.
 * Entry: which colors in the low byte and the source's bank in the high one, the palette's address in bank
 * 7F, the source's address. Exit: nothing.
 */
void TitlePaletteLoad(u16 bank_colors, u16 palette, u16 from)
{
    u32 source = AT(HI(bank_colors), from);
    u16 to = (u16)(((bank_colors & 0x00F0) >> 3) + palette);
    u16 colors = (bank_colors & 0x000F) + 1;
    u16 i;

    for (i = 0; i < colors; i++) {
        wr16(PALETTE_FIRST + to, rd16(source + i * 2u));
        to = (u16)(to + 2);
    }
}

/*
 * @routine E0:BD09 TitlePaletteSendPlain
 * WHAT IT DOES: Has a palette shown in black, but for its first visible color, which is white.
 * HOW: As TitlePaletteSend, but the 32 bytes come from a table right before this routine, so the palette in
 * memory stays as it is. The original leaves the palette's number in A. Nothing in the program calls it.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: the palette's address in bank 7F. Exit: nothing.
 */
void TitlePaletteSendPlain(u16 palette)
{
    enum { PLAIN_COLORS = 0xBCE9 };
    u16 transfer = TitleTransferTake(TRANSFER_COLORS);

    (void)fill_transfer(transfer, palette, PLAIN_COLORS, 0x7E);
    (void)TitleTransferAsk(transfer);
}

/*
 * @routine E0:BD4F TitlePaletteTurnDown
 * WHAT IT DOES: Turns a stretch of a palette's colors by one, each to the next lower place.
 * HOW: Keeps the lowest one, moves the others down and puts it at the top. Nothing is done if the last is
 * not above the first. Nothing in the program calls it.
 * WAITS: no.
 * Entry: the first color in the low byte and the last in the high one, the palette's address in bank 7F.
 * Exit: nothing.
 */
void TitlePaletteTurnDown(u16 last_first, u16 palette)
{
    u8 first = LO(last_first), last = HI(last_first);
    u16 at, kept, left;

    if (last <= first) {
        return;
    }
    at = (u16)(palette + first * 2);
    kept = rd16(PALETTE_FIRST + at);
    for (left = last - first; left != 0; left--) {
        wr16(PALETTE_FIRST + at, rd16(PALETTE_NEXT_COLOR + at));
        at = (u16)(at + 2);
    }
    wr16(PALETTE_FIRST + at, kept);
}

/*
 * @routine E0:BDA7 TitlePaletteTurnUp
 * WHAT IT DOES: Turns a stretch of a palette's colors by one, each to the next higher place.
 * HOW: Keeps the highest one, moves the others up from the top and puts it at the bottom. Nothing is done if
 * the last is not above the first. Nothing in the program calls it.
 * WAITS: no.
 * Entry: the first color in the low byte and the last in the high one, the palette's address in bank 7F.
 * Exit: nothing.
 */
void TitlePaletteTurnUp(u16 last_first, u16 palette)
{
    u8 first = LO(last_first), last = HI(last_first);
    u16 at, kept, left;

    if (last <= first) {
        return;
    }
    at = (u16)(palette + last * 2);
    kept = rd16(PALETTE_FIRST + at);
    for (left = last - first; left != 0; left--) {
        at = (u16)(at - 2);
        wr16(PALETTE_NEXT_COLOR + at, rd16(PALETTE_FIRST + at));
    }
    wr16(PALETTE_FIRST + at, kept);
}

/*
 * @routine E0:BE01 TitlePaletteNumber
 * WHAT IT DOES: Tells the number of a palette, 0 to 7, from its address.
 * HOW: The original takes the table's address from X, divides by 32 and leaves the low three bits in A. As
 * nothing in the program calls it, and nobody gets the number, only the look at the table's address is left.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitlePaletteNumber(void)
{
    (void)rd16(title_palettes);
}

/*
 * @routine E0:BE1F TitlePaletteKeep
 * WHAT IT DOES: Puts a second copy of a palette aside.
 * HOW: Copies its 32 bytes to 512 bytes further on. Nothing in the program calls it.
 * WAITS: no.
 * Entry: the palette's address in bank 7F. Exit: nothing.
 */
void TitlePaletteKeep(u16 palette)
{
    (void)TitleMemoryCopyUp(PALETTE_BYTES, palette, (u16)(palette + SECOND_COPY));
}

/*
 * @routine E0:BE3C TitlePaletteRestore
 * WHAT IT DOES: Fetches the second copy of a palette back.
 * HOW: Copies its 32 bytes from 512 bytes further on. Nothing in the program calls it.
 * WAITS: no.
 * Entry: the palette's address in bank 7F. Exit: nothing.
 */
void TitlePaletteRestore(u16 palette)
{
    (void)TitleMemoryCopyUp(PALETTE_BYTES, (u16)(palette + SECOND_COPY), palette);
}
