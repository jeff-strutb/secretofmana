/* Where the scenery's picture goes: its tilemap, and its tiles one at a time as they are unpacked. */
#include "som.h"

/* The set of 256 color tiles that the picture is made of, and its tilemap's number. */
enum { TILE_SET = 0x43, TILEMAP = 0x10, TILE_BYTES = 64 };

/* The picture in blocks of 2 by 2 tiles. A line of blocks is two lines of the tilemap. */
enum {
    BLOCK_LINES = VER(12, 13), BLOCKS_A_LINE = 16, BLOCK_LINE_BYTES = 0x80,
    PICTURE_BYTES = BLOCK_LINES * BLOCK_LINE_BYTES, PICTURE_TILES = VER(0x0180, 0x01A0)
};

/* One tile in the tilemap's buffer, the one right of it, and the two under them. */
#define TILE_TOP_LEFT     title_record_head
#define TILE_TOP_RIGHT    (title_record_head + 2)
#define TILE_BOTTOM_LEFT  title_text_numbers_transfer
#define TILE_BOTTOM_RIGHT title_text_colors_1

/*
 * @routine E0:BE5B TitleSceneryLayTilemap
 * WHAT IT DOES: Gets the scenery's tiles and tilemap ready, before the picture is unpacked.
 * HOW: The tiles are numbered in the order in which they will come: block by block from left to right,
 * lines of blocks from the bottom up, and in a block down on the left, then up on the right. The part under
 * the picture is filled from a table, and the tilemap is sent.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: nothing.
 */
void TitleSceneryLayTilemap(void)
{
    u16 line, tile = 0;
    int i, block;

    (void)TitleTilesOpen(TILE_SET, PICTURE_TILES);
    line = TitleTilemapOpen(TILEMAP);
    wr16(title_scenery_tilemap, line);
    line = (u16)(line + PICTURE_BYTES);
    for (i = 0; i < BLOCK_LINES; i++) {
        u16 to;

        line = (u16)(line - BLOCK_LINE_BYTES);
        to = line;
        for (block = 0; block < BLOCKS_A_LINE; block++) {
            wr16(TILE_TOP_LEFT + to, tile);
            wr16(TILE_BOTTOM_LEFT + to, (u16)(tile + 1));
            wr16(TILE_BOTTOM_RIGHT + to, (u16)(tile + 2));
            wr16(TILE_TOP_RIGHT + to, (u16)(tile + 3));
            tile = (u16)(tile + 4);
            to = (u16)(to + 4);
        }
    }
    TitleSceneryTilemapTail((u16)(rd16(title_scenery_tilemap) + PICTURE_BYTES));
    TitleTilemapSend(rd16(title_scenery_tilemap));
}

/*
 * @routine E0:BEDD TitleSceneryRenewTiles
 * WHAT IT DOES: Makes the scenery's set of tiles anew, twice as large, with some tiles already taken.
 * HOW: Gives the old set back, makes the new one and takes tiles from it one by one, throwing their places
 * away. A count of 0 stands for 65536.
 * WAITS: no.
 * Entry: how many tiles are to count as taken. Exit: nothing.
 */
void TitleSceneryRenewTiles(u16 taken)
{
    TitleTilesClose(TILE_SET);
    (void)TitleTilesOpen(TILE_SET, PICTURE_TILES * 2);
    do {
        (void)TitleTileTake(TILE_SET);
        taken = (u16)(taken - 1);
    } while (taken != 0);
}

/*
 * @routine E0:BF10 TitleSceneryFreeTilemap
 * WHAT IT DOES: Gives back the scenery's tilemap and its tiles.
 * HOW: One call for each.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSceneryFreeTilemap(void)
{
    u16 a = TitleTilemapClose(rd16(title_scenery_tilemap));

    TitleTilesClose(W(HI(a), TILE_SET));
}

/*
 * @routine E0:BF2A TitleSceneryAddTile
 * WHAT IT DOES: Puts the scenery's next tile into video memory.
 * HOW: Copies its 64 bytes into memory taken for it, takes the next place in the set of tiles and asks for
 * the transfer, which gives the memory back once the tile is sent.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: the bank of the tile in the low byte of A, its address. Exit: X as the asking for the transfer
 * leaves it.
 */
u16 TitleSceneryAddTile(u16 bank, u16 tile)
{
    enum { GIVE_BACK = 0xFF };
    u16 copy = TitleMemoryTake(TILE_BYTES);
    u16 vram;

    TitleMemoryCopyFar(copy, 0x7F, tile, LO(bank), TILE_BYTES);
    vram = TitleTileTake(TILE_SET);
    return TitleTileSend(W(GIVE_BACK, 0x7F), vram, copy);
}
