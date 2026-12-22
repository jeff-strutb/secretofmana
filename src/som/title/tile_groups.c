/* The title program's tiles in video memory: eight groups, one for each use, and who holds each tile. */
#include "som.h"

/* A group's record, eight bytes, eight of them from the address in title_tile_groups. */
#define GROUP_BLOCK  title_record_head /* its first 2 KB block of video memory */
#define GROUP_BLOCKS (title_record_head + 1) /* how many blocks */
#define GROUP_DEPTH  (title_record_head + 2) /* 1 for 4 colors, 2 for 16, 3 for 256 */
#define GROUP_NEXT   (title_record_head + 4) /* where the search for a free tile starts */
#define GROUP_OWNERS (title_record_head + 6) /* a byte for each tile: the thread that holds it, or 0 */
enum { GROUPS = 8, GROUP_BYTES = 8 };

/* A group's number: the depth in bits 0 and 1, the use in the others. */
enum {
    DEPTH_BITS = 0x03, USE_BITS = 0xFC,
    USE_LAYER_1 = 0x40, USE_LAYER_2 = 0x44, USE_LAYER_3 = 0x48, USE_SPRITES = 0x80
};
enum { DEPTH_4_COLORS = 1, DEPTH_16_COLORS = 2, DEPTH_256_COLORS = 3 };

/* The program's own copy of a screen register, lent out by TitleRegisterTake and queued by TitleRegisterQueue. */
#define REGISTER_VALUE (title_record_head + 2)
enum { REG_OBSEL = 0x01, REG_BG12NBA = 0x0B, REG_BG34NBA = 0x0C };

/* A transfer to be made in the vertical blank. */
#define TRANSFER_FROM  (title_record_head + 2)
#define TRANSFER_BANK  (title_record_head + 4)
#define TRANSFER_BYTES (title_record_head + 5)
#define TRANSFER_TO    (title_record_head + 10)
enum { TRANSFER_VRAM = 1, GIVE_SOURCE_BACK = 8 };

enum { NO_TILE = 0xFFFF };

/*
 * @routine E0:8000 TitleTilesInit
 * WHAT IT DOES: Makes the table of the tile groups, all empty.
 * HOW: Takes 64 bytes filled with 0 and keeps their address.
 * WAITS: no.
 * Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
 */
void TitleTilesInit(u16 a)
{
    u16 table = TitleMemoryTakeFilled(W(HI(a), 0), GROUPS * GROUP_BYTES);

    wr16(title_tile_groups, table);
}

/*
 * @routine E0:801A TitleTilesFreeAll
 * WHAT IT DOES: Gives back all tile groups and the table itself.
 * HOW: For each group its list of owners goes back if there is one, and the video memory if its block is not
 * 0. The table's address is left as it was. Nothing in the program calls it.
 * WAITS: no.
 * Entry: X, which is not used. Exit: nothing.
 */
void TitleTilesFreeAll(u16 unused)
{
    u16 group = rd16(title_tile_groups);
    int i;

    (void)unused;
    if (group == 0) {
        return;
    }
    for (i = 0; i < GROUPS; i++) {
        u16 owners = rd16(GROUP_OWNERS + group);
        u8 block;

        if (owners != 0) {
            TitleMemoryGive(owners);
        }
        block = rd8(GROUP_BLOCK + group);
        if (block != 0) {
            (void)TitleVramGive(block);
        }
        group = (u16)(group + GROUP_BYTES);
    }
    TitleMemoryGive(rd16(title_tile_groups));
}

/*
 * @routine E0:805F TitleTilesOfGroup
 * WHAT IT DOES: Finds a tile group's record.
 * HOW: Bits 2 to 4 and bits 4 to 6 of the number laid over each other are the record's number; the
 * multiplier makes it times 8, with interrupts off.
 * WAITS: no.
 * Entry: the group's number in the low byte. Exit: the record's address in bank 7F.
 */
u16 TitleTilesOfGroup(u16 a)
{
    u8 number = LO(a);
    u8 record = (u8)(number >> 2 | number >> 4) & 7;
    u16 offset;

    wr16(WRMPYA, W(GROUP_BYTES, record));
    offset = rd16(RDMPYL) & 0x00FF;
    return (u16)(offset + rd16(title_tile_groups));
}

/* Changes some bits of a screen register, to be written in the next vertical blank. */
static void change_register(u8 number, u8 keep, u8 bits)
{
    u16 copy = TitleRegisterTake(number).x;
    u8 value = rd8(REGISTER_VALUE + copy) & keep;

    wr8(REGISTER_VALUE + copy, value | bits);
    (void)TitleRegisterQueue(copy);
}

/*
 * @routine E0:809B TitleTilesOpen
 * WHAT IT DOES: Makes a tile group: room in video memory for a number of tiles, a list of who holds them, and
 * the screen register that tells the layer or the sprites where their tiles are.
 * HOW: The list has a byte for each tile. The tiles are counted in units of 4 colors, 128 to a block of 2 KB,
 * and rounded up. The number without its low two bits is the owner's mark in the map of video memory. The
 * registers want the place in steps of 8 KB for a layer and 16 KB for the sprites. If no video memory is
 * free, the $FF that says so is stored as the block all the same.
 * WAITS: no.
 * Entry: the group's number in the low byte, how many tiles. Exit: the group's word address in video memory,
 * in both.
 */
struct r_a16_x16 TitleTilesOpen(u16 a, u16 tiles)
{
    struct r_a16_x16 place;
    u8 number = LO(a), use = number & USE_BITS;
    u16 group = TitleTilesOfGroup(a);
    u16 owners = TitleMemoryTakeFilled(0x0000, tiles);
    u16 bit, blocks;
    u8 block, step;

    wr16(GROUP_OWNERS + group, owners);
    wr16(GROUP_NEXT + group, owners);
    wr8(GROUP_DEPTH + group, number & DEPTH_BITS);

    for (bit = TitleBitOfNumber((u8)((number & DEPTH_BITS) - 1)); (bit & 1) == 0; bit >>= 1) {
        tiles = (u16)(tiles << 1);
    }
    blocks = (u16)(tiles + 0x7F) >> 7;
    wr8(GROUP_BLOCKS + group, LO(blocks));
    block = TitleVramTake(W(use, blocks));
    wr8(GROUP_BLOCK + group, block);

    step = block >> 2;
    switch (use) {
    case USE_SPRITES:
        change_register(REG_OBSEL, 0xF8, step >> 1);
        break;
    case USE_LAYER_1:
        change_register(REG_BG12NBA, 0xF0, step);
        break;
    case USE_LAYER_2:
        change_register(REG_BG12NBA, 0x0F, (u8)(step << 4));
        break;
    case USE_LAYER_3:
        change_register(REG_BG34NBA, 0xF0, step);
        break;
    default:
        change_register(REG_BG34NBA, 0x0F, (u8)(step << 4));
        break;
    }

    block = rd8(GROUP_BLOCK + group);
    place.a = W((u8)(block << 2), 0);
    place.x = place.a;
    return place;
}

/*
 * @routine E0:81AA TitleTilesClose
 * WHAT IT DOES: Gives back a tile group's video memory and its list of owners.
 * HOW: List, block and number of blocks become 0 in the record first.
 * WAITS: no.
 * Entry: the group's number in the low byte. Exit: nothing.
 */
void TitleTilesClose(u16 a)
{
    u16 group = TitleTilesOfGroup(a);
    u16 owners = rd16(GROUP_OWNERS + group);
    u16 block;

    wr16(GROUP_OWNERS + group, 0);
    block = rd16(GROUP_BLOCK + group);
    wr16(GROUP_BLOCK + group, 0);
    TitleMemoryGive(owners);
    (void)TitleVramGive(block);
}

/*
 * @routine E0:81D6 TitleTileTake
 * WHAT IT DOES: Takes a free tile of a group for the running thread.
 * HOW: Looks through the list of owners from the tile that was taken last, around its end, until it is back
 * there. The list's end is worked out from the group's blocks and its depth. The thread's number goes into
 * the list.
 * WAITS: no.
 * Entry: the group's number in the low byte. Exit: the tile's word address in video memory, or $FFFF if all
 * are taken.
 */
u16 TitleTileTake(u16 a)
{
    u16 group = TitleTilesOfGroup(a);
    u16 start = rd16(GROUP_NEXT + group);
    u16 owners = rd16(GROUP_OWNERS + group);
    u16 depth = rd16(GROUP_DEPTH + group) & 0x00FF;
    u16 tiles = (u16)((rd16(GROUP_BLOCKS + group) & 0x00FF) << 8);
    u16 end, tile = start, words, block;

    do {
        tiles >>= 1;
        depth--;
    } while (depth != 0);
    end = (u16)(tiles + owners);

    while (rd8(title_record_head + tile) != 0) {
        tile = (u16)(tile + 1);
        if (tile >= end) {
            tile = owners;
        }
        if (tile == start) {
            return NO_TILE;
        }
    }
    wr8(title_record_head + tile, TitleThreadSelf().a);
    wr16(GROUP_NEXT + group, tile);

    words = (u16)((u16)(tile - owners) << 5);
    depth = rd16(GROUP_DEPTH + group);
    if (depth != DEPTH_256_COLORS) {
        words >>= 1;
        if (depth != DEPTH_16_COLORS) {
            words >>= 1;
        }
    }
    block = (u16)((rd16(GROUP_BLOCK + group) & 0x00FF) << 2);
    return (u16)(W(LO(block), HI(block)) + words);
}

/*
 * @routine E0:8277 TitleTileGive
 * WHAT IT DOES: Gives one tile back.
 * HOW: The map of video memory tells whose block it lies in, and that mark which group. From the way to the
 * group's start and the depth comes the tile's number; its owner becomes 0, and the next search starts there.
 * Nothing in the program calls it.
 * WAITS: no.
 * Entry: the tile's word address in video memory. Exit: nothing.
 */
void TitleTileGive(u16 address)
{
    u16 group = TitleTilesOfGroup(TitleVramOwner(address));
    u16 depth = rd16(GROUP_DEPTH + group) & DEPTH_BITS;
    u16 start = (u16)((rd16(GROUP_BLOCK + group) & 0x00FF) << 10);
    u16 tile = (u16)(address - start) >> 3;

    if (depth != DEPTH_4_COLORS) {
        tile >>= 1;
        if (depth != DEPTH_16_COLORS) {
            tile >>= 1;
        }
    }
    tile = (u16)(tile + rd16(GROUP_OWNERS + group));
    wr16(GROUP_NEXT + group, tile);
    wr8(title_record_head + tile, 0);
}

/*
 * @routine E0:82D4 TitleTileSend
 * WHAT IT DOES: Has one tile copied to video memory in the next vertical blank.
 * HOW: The map of video memory and the group's depth tell how many bytes the tile has: 16, 32 or 64. If asked
 * for, the memory the tile comes from is given back once it is sent.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: the tile's bank in the low byte, anything but 0 in the high byte to have its memory given back; the
 * word address in video memory; the tile's address. Exit: X as the asking for the transfer leaves it.
 */
u16 TitleTileSend(u16 a, u16 address, u16 from)
{
    u16 transfer = TitleTransferTake(HI(a) != 0 ? TRANSFER_VRAM | GIVE_SOURCE_BACK : TRANSFER_VRAM);
    u16 group = TitleTilesOfGroup(TitleVramOwner(address));
    u16 depth = rd16(GROUP_DEPTH + group);

    wr16(TRANSFER_BYTES + transfer, (u16)(TitleBitOfNumber(LO(depth)) << 3));
    wr16(TRANSFER_TO + transfer, address);
    wr16(TRANSFER_FROM + transfer, from);
    wr8(TRANSFER_BANK + transfer, LO(a));
    return TitleTransferAsk(transfer).x;
}
