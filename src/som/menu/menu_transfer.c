/* The menu's pictures and colors on their way to the picture chip. */
#include "som.h"

enum {
    DMA_BYTES_TO_ONE = 0, DMA_WORDS = 1,        /* how channel 7 writes */
    TO_OAM = 0x04, TO_VRAM = 0x18, TO_CGRAM = 0x22,
    CHANNEL_7 = 0x80
};

/*
 * @routine C0:1F5B MenuSendSprites
 * WHAT IT DOES: Copies the menu's sprite list to the picture chip.
 * HOW: Channel 7, all $220 bytes from $7E:9C00.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendSprites(void)
{
    wr16(OAMADDL, 0);
    wr8(DMAP7, DMA_BYTES_TO_ONE);
    wr8(BBAD7, TO_OAM);
    wr16(A1T7L, PTR(window_map));
    wr8(A1B7, BANK(window_map));
    wr16(DAS7L, 0x0220);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C0:1F97 MenuSendBackground
 * WHAT IT DOES: Sends the pattern behind the windows: its tiles, colors and tile map.
 * HOW: Tiles from C7:FC00 to VRAM $4000, 16 colors from C7:FBE0 to entry 32. The
 * map is one block of four by four cells repeated eight times across and eight
 * down, built at $7E:9000 and sent to VRAM $4800.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendBackground(void)
{
    wr16(VMADDL, 0x4000);
    wr16(menu_dma_bytes, 0x0400);
    wr16(menu_dma_source, 0xFC00);
    MenuSendVramFromC7();
    wr8(CGADD, 0x20);
    wr16(menu_dma_source, PTR(background_colors));
    wr16(menu_dma_bytes, 0x0020);
    MenuSendColorsFromC7();

    u16 at = 0;
    wr8(menu_count_outer, 8);
    do {
        wr8(menu_count_inner, 8);
        do {
            MenuBackgroundBlock(at);
            at += 8;
        } while (dec8(menu_count_inner) != 0);
        at += 0x00C0;                   /* the block's other three rows */
    } while (dec8(menu_count_outer) != 0);

    wr16(VMADDL, 0x4800);
    wr16(menu_dma_bytes, 0x0800);
    wr16(menu_dma_source, PTR(menu_tilemap));
    (void)MenuSendVram();
}

/*
 * @routine C0:2010 MenuSendCursorTiles
 * WHAT IT DOES: Sends two small tiles for sprites and three colors for them.
 * HOW: The ROM has two bit planes a tile; the other two are sent as zeros. The
 * colors go to entry 129 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendCursorTiles(void)
{
    wr16(VMADDL, 0x4200);
    u16 from = 0;
    for (u16 tile = 2; tile != 0; tile--) {
        for (u16 row = 8; row != 0; row--) {
            wr16(VMDATAL, rd16(small_cursor_tiles + from));
            from += 2;
        }
        for (u16 row = 8; row != 0; row--) {
            wr16(VMDATAL, 0);
        }
    }
    wr8(CGADD, 0x81);
    for (u16 i = 0x30; i != 0x36; i++) {
        wr8(CGDATA, rd8(menu_colors + i));
    }
}

/*
 * @routine C0:205A MenuBackgroundBlock
 * WHAT IT DOES: Puts one block of the background's pattern into the tile map being built.
 * HOW: Four rows of four cells, eight bytes each, 64 bytes from row to row.
 * WAITS: no.
 * Entry: the block's offset in the map. Exit: nothing.
 */
void MenuBackgroundBlock(u16 at)
{
    u16 from = 0;
    wr8(menu_count_rows, 4);
    do {
        for (u8 n = 8; n != 0; n--) {
            wr8(menu_tilemap + at, rd8(background_block + from));
            from++;
            at++;
        }
        at += 0x0038;
    } while (dec8(menu_count_rows) != 0);
}

/*
 * @routine C0:2082 MenuSendGaugeTiles
 * WHAT IT DOES: Sends the tiles made for the window edit screen and the eight colors
 * being mixed there.
 * HOW: $120 bytes from $7E:9400 to VRAM $61F0; the colors from $7E:A1A4 to entry 24 on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendGaugeTiles(void)
{
    wr16(menu_dma_bytes, 0x0120);
    wr16(text_vram_next, 0x61F0);
    (void)TextSendMenuLine();
    wr8(CGADD, 0x18);
    wr16(menu_dma_source, PTR(text_line_buffer));
    wr16(menu_dma_bytes, 0x0010);
    MenuSendColorsFromRam();
}

#if !JP
/*
 * @routine C0:20E4 MenuSendColorsFor
 * WHAT IT DOES: Sends the menu's colors for the way the menu was opened.
 * HOW: Hands the number on; in the original it goes over the stack.
 * WAITS: no.
 * Entry: the number the menu was opened with. Exit: nothing.
 */
void MenuSendColorsFor(u8 opened_for)
{
    MenuSendColors(opened_for);
}
#endif

/*
 * @routine C0:20E5 MenuSendColors
 * WHAT IT DOES: Builds and sends the menu's first 32 colors.
 * HOW: Entry 0 is the background's own first color. Then ten palettes of four
 * colors are laid out with three each from D2:DBC0; the first of the four is left
 * as the buffer has it. Only the first eight are sent. The American version then
 * exchanges some of them for two ways of opening the menu.
 * WAITS: no.
 * Entry: the number the menu was opened with; the Japanese version ignores it.
 * Exit: nothing.
 */
void MenuSendColors(u8 opened_for)
{
    wr8(menu_tilemap, rd8(background_colors));
    wr8(menu_tilemap + 1, rd8(background_colors + 1));
    u16 from = 0, to = 2;
    wr8(menu_count_inner, 10);
    do {
        for (u8 n = 6; n != 0; n--) {
            wr8(menu_tilemap + to, rd8(menu_colors + from));
            from++;
            to++;
        }
        to += 2;
    } while (dec8(menu_count_inner) != 0);
#if JP
    (void)opened_for;
#else
    MenuColorsExchange(opened_for);
#endif
    wr8(CGADD, 0);
    wr16(menu_dma_source, PTR(menu_tilemap));
    wr16(menu_dma_bytes, 0x0040);
    MenuSendColorsFromRam();
}

#if !JP
/*
 * @routine C0:212F MenuColorsExchange
 * WHAT IT DOES: Gives four palettes other colors when the menu was opened as number 4 or 5.
 * HOW: Palettes 3 and 5 get the third set of D2:DBC0, palettes 2 and 4 the seventh.
 * WAITS: no.
 * Entry: the number the menu was opened with. Exit: nothing.
 */
void MenuColorsExchange(u8 opened_for)
{
    if (opened_for != 4 && opened_for != 5) {
        return;
    }
    for (u16 i = 0; i != 6; i++) {
        u8 color = rd8(menu_colors + 0x0C + i);
        wr8(menu_tilemap + 24 + 2 + i, color);
        wr8(menu_tilemap + 40 + 2 + i, color);
    }
    for (u16 i = 0; i != 6; i++) {
        u8 color = rd8(menu_colors + 0x24 + i);
        wr8(menu_tilemap + VER(16, 10) + 2 + i, color);
        wr8(menu_tilemap + 32 + 2 + i, color);
    }
}
#endif

/*
 * @routine C0:23BA TextSendMenuLine
 * WHAT IT DOES: Sends the tiles of the line of text that was just made.
 * HOW: From $7E:9400 to the VRAM address in $A18C, as many bytes as $A191 says.
 * WAITS: no.
 * Entry: nothing. Exit: A as the transfer leaves it.
 */
u16 TextSendMenuLine(void)
{
    wr16(VMADDL, rd16(text_vram_next));
    wr16(menu_dma_source, PTR(window_tile_buffer));
    return MenuSendVram();
}

/*
 * @routine C0:25AD MenuSendTileMap
 * WHAT IT DOES: Sends the whole tile map of windows and text.
 * HOW: $800 bytes from $7E:9000 to VRAM $5800.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendTileMap(void)
{
    wr16(VMADDL, 0x5800);
    wr16(menu_dma_bytes, 0x0800);
    wr16(menu_dma_source, PTR(menu_tilemap));
    (void)MenuSendVram();
}

/*
 * @routine C0:25C8 MenuSendVramFromC7
 * WHAT IT DOES: Sends data from bank C7 to VRAM.
 * HOW: The general routine with that bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendVramFromC7(void)
{
    (void)MenuSendVramFromBank(0xC7);
}

/*
 * @routine C0:25CC MenuSendVram
 * WHAT IT DOES: Sends data from work RAM to VRAM.
 * HOW: The general routine with bank 7E.
 * WAITS: no.
 * Entry: nothing. Exit: A as the transfer leaves it.
 */
u16 MenuSendVram(void)
{
    return MenuSendVramFromBank(0x7E);
}

/*
 * @routine C0:25CE MenuSendVramFromBank
 * WHAT IT DOES: Sends data to VRAM, where the address register already points.
 * HOW: Channel 7, two bytes a word; offset in $A194, size in $A191.
 * WAITS: no.
 * Entry: the source's bank. Exit: A, whose high byte is the source offset's; the
 * text routine called after it takes that along.
 */
u16 MenuSendVramFromBank(u8 bank)
{
    wr8(A1B7, bank);
    wr16(DAS7L, rd16(menu_dma_bytes));
    u16 from = rd16(menu_dma_source);
    wr16(A1T7L, from);
    wr8(DMAP7, DMA_WORDS);
    wr8(BBAD7, TO_VRAM);
    wr8(MDMAEN, CHANNEL_7);
    return W(HI(from), CHANNEL_7);
}

/*
 * @routine C0:25F7 MenuSendColorsFromC7
 * WHAT IT DOES: Sends colors from bank C7.
 * HOW: The general routine with that bank.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendColorsFromC7(void)
{
    MenuSendColorsFromBank(0xC7);
}

/*
 * @routine C0:25FB MenuSendColorsFromRam
 * WHAT IT DOES: Sends colors from work RAM.
 * HOW: The general routine with bank 7E.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSendColorsFromRam(void)
{
    MenuSendColorsFromBank(0x7E);
}

/*
 * @routine C0:25FD MenuSendColorsFromBank
 * WHAT IT DOES: Sends colors to the picture chip, from the entry already chosen on.
 * HOW: Channel 7; offset in $A194, size in $A191.
 * WAITS: no.
 * Entry: the source's bank. Exit: nothing.
 */
void MenuSendColorsFromBank(u8 bank)
{
    wr8(A1B7, bank);
    wr16(A1T7L, rd16(menu_dma_source));
    wr16(DAS7L, rd16(menu_dma_bytes));
    wr8(DMAP7, DMA_BYTES_TO_ONE);
    wr8(BBAD7, TO_CGRAM);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C0:279E MenuSendEditedRows
 * WHAT IT DOES: On the window edit screen, sends the four rows of the tile map that show
 * the window pattern.
 * HOW: From $7E:9182 to VRAM $58C1; $78 bytes each time, so that a transfer runs on into
 * the row the next one sends again.
 * WAITS: no.
 * Entry: nothing. Exit: Y, always $9182.
 */
u16 MenuSendEditedRows(void)
{
    u16 first = PTR(menu_tilemap) + 0x0182;
    wr8(menu_count_rows, 4);
    wr16(menu_scratch, 0x58C1);
    wr16(menu_dma_source, first);
    do {
        u16 to = rd16(menu_scratch);
        wr16(VMADDL, to);
        wr16(menu_dma_bytes, 0x0078);
        (void)MenuSendVram();
        wr16(menu_scratch, (u16)(to + 0x0020));
        wr16(menu_dma_source, (u16)(rd16(menu_dma_source) + 0x0040));
    } while (dec8(menu_count_rows) != 0);
    return first;
}
