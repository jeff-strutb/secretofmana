/* Text and windows go to the video RAM in the vertical blank. */
#include "som.h"

enum {
    MODE_SPRITES = 7,
    SEND_TILES = 0x02, SEND_MAP = 0x40, SEND_CLEAR = 0x20,          /* text_status */
    MAP_TEXT = 0x01, MAP_DOTS = 0x04, MAP_EMPTY = 0x08,             /* window_requests */
    DMA_WORDS = 0x01, DMA_WORDS_FIXED = 0x09,
    DMA_TO_VMDATA = 0x18,
    BANK_RAM = 0x7E,
    CHANNEL_7 = 0x80
};

/* The tiles of the text, or one row of them, from work RAM to the video RAM. */
static void send_tiles(u16 to, u16 from)
{
    wr16(VMADDL, to);
    wr16(DAS7L, rd16(window_tiles_bytes));
    wr8(DMAP7, DMA_WORDS);
    wr8(BBAD7, DMA_TO_VMDATA);
    wr16(A1T7L, from);
    wr8(A1B7, BANK_RAM);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C0:1BF7 TextSendAll
 * WHAT IT DOES: Sends what the text and its window have ready to the video RAM.
 * HOW: The tiles, then the map; then the requests are taken back. Sprite text has
 * no map, and its bit for clearing stays.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSendAll(void)
{
    TextSendTiles();
    WindowSendMap();
    clear8(text_status, rd8(text_mode) == MODE_SPRITES ? 0x5A : 0x5E);
}

/*
 * @routine C0:1C1A WindowSendMap
 * WHAT IT DOES: Sends the window's tile map to the video RAM when that is asked for.
 * HOW: By DMA on channel 7. A request to empty the map comes first and takes the
 * other one back. One bit of window_requests chooses between two maps and two places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WindowSendMap(void)
{
    if (rd8(text_mode) == MODE_SPRITES) {
        return;
    }
    if (rd8(window_requests) & MAP_EMPTY) {
        WindowClearMap();
    }
    if (!(rd8(text_status) & SEND_MAP)) {
        return;
    }
    if (rd8(window_requests) & MAP_TEXT) {
        wr16(VMADDL, 0x5800);
        wr16(A1T7L, 0x9400);
    } else {
        wr16(VMADDL, 0x5820);
        wr16(A1T7L, 0x9C00);
    }
    wr16(DAS7L, rd16(window_map_bytes));
    wr8(DMAP7, DMA_WORDS);
    wr8(BBAD7, DMA_TO_VMDATA);
    wr8(A1B7, BANK_RAM);
    clear8(text_status, SEND_MAP | SEND_TILES);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C0:1C75 WindowClearMap
 * WHAT IT DOES: Empties the window's tile map in the video RAM.
 * HOW: A DMA of one word of 0 with a fixed source, as long as the map is. The
 * request for the map itself is taken back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WindowClearMap(void)
{
    if (!(rd8(money_window_open) & 1)) {
        clear8(text_status, SEND_MAP | SEND_CLEAR);
    }
    clear8(text_status, SEND_MAP);
    clear8(window_requests, MAP_EMPTY);
    wr16(VMADDL, 0x5820);
    wr16(menu_tilemap, 0);
    wr16(A1T7L, PTR(menu_tilemap));
    wr16(DAS7L, rd16(window_map_bytes));
    wr8(DMAP7, DMA_WORDS_FIXED);
    wr8(BBAD7, DMA_TO_VMDATA);
    wr8(A1B7, BANK_RAM);
    wr8(MDMAEN, CHANNEL_7);
}

/*
 * @routine C0:1CBE TextSendTiles
 * WHAT IT DOES: Sends the text's new tiles to the video RAM when that is asked for.
 * HOW: Three kinds of request, one routine each; sprite text and window text look for
 * themselves which of them is meant.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSendTiles(void)
{
    if (rd8(window_requests) & MAP_DOTS) {
        TextSendTwoBlocks();
    }
    if (rd8(text_status) & SEND_TILES) {
        TextSendSpriteTiles();
        TextSendWindowTiles();
        clear8(text_status, 0x0A);
    }
}

/*
 * @routine C0:1CDE TextSendSpriteTiles
 * WHAT IT DOES: Sends a block of sprite text to the video RAM.
 * HOW: Two DMAs, the upper row of tiles and the lower one, text_vram_row_step words further on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSendSpriteTiles(void)
{
    if (rd8(text_mode) != MODE_SPRITES) {
        return;
    }
    u16 from = 0x9400;
    u16 to = rd16(window_tiles_vram);
    for (u8 row = 0; row < 2; row++) {
        send_tiles(to, from);
        to = (u16)(to + rd16(text_vram_row_step));
        from = (u16)(from + rd16(window_tiles_bytes));
    }
}

/*
 * @routine C0:1D24 TextSendWindowTiles
 * WHAT IT DOES: Sends new tiles of a window's text to the video RAM.
 * HOW: One DMA, to window_tiles_vram, of window_tiles_bytes bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSendWindowTiles(void)
{
    if (rd8(text_mode) == MODE_SPRITES) {
        return;
    }
    send_tiles(rd16(window_tiles_vram), 0x9400);
}

/*
 * @routine C0:1D52 TextSendTwoBlocks
 * WHAT IT DOES: Sends 256 bytes of tiles to the video RAM and fills the 256 behind them.
 * HOW: The second DMA has a fixed source: the word at (window_tile_buffer + 256), over and over.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSendTwoBlocks(void)
{
    clear8(window_requests, MAP_DOTS);
    wr16(VMADDL, 0x7440);
    wr8(DMAP7, DMA_WORDS);
    wr16(A1T7L, 0x9400);
    TextSendBlock();
    wr16(VMADDL, 0x7540);
    wr8(DMAP7, DMA_WORDS_FIXED);
    wr16(A1T7L, 0x9500);
    TextSendBlock();
}

/*
 * @routine C0:1D81 TextSendBlock
 * WHAT IT DOES: Starts a DMA of 256 bytes from work RAM to the video RAM.
 * HOW: Channel 7; the places and the way are set already.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextSendBlock(void)
{
    wr16(DAS7L, 0x0100);
    wr8(BBAD7, DMA_TO_VMDATA);
    wr8(A1B7, BANK_RAM);
    wr8(MDMAEN, CHANNEL_7);
}
