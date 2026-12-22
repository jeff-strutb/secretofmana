/* The title program's tilemaps: one record for each background layer, its buffer and its video memory. */
#include "som.h"

/* A layer's record, eight bytes, four of them from the address in title_tilemaps. */
enum { LAYERS = 4, TILEMAP_BYTES = 8 };
#define TILEMAP_BLOCK  title_record_head /* its first 2 KB block of video memory */
#define TILEMAP_PAGES  (title_record_head + 1) /* its size in 256 bytes */
#define TILEMAP_BUFFER (title_record_head + 2) /* the buffer in bank 7F */
#define TILEMAP_WORD_4 (title_record_head + 4)
#define TILEMAP_WORD_6 (title_record_head + 6)

/* The program's own copy of a screen register, lent out by TitleRegisterTake and queued by TitleRegisterQueue. */
#define REGISTER_VALUE (title_record_head + 2)
enum { REG_BG1SC = 0x07, REG_BG1HOFS = 0x0D, REG_BG1VOFS = 0x0E };

/* A transfer to be made in the vertical blank. */
#define TRANSFER_FROM  (title_record_head + 2)
#define TRANSFER_BANK  (title_record_head + 4)
#define TRANSFER_BYTES (title_record_head + 5)
#define TRANSFER_TO    (title_record_head + 10)
enum { TRANSFER_VRAM = 1 };

/*
 * @routine E0:C6B1 TitleTilemapInit
 * WHAT IT DOES: Makes the table of the four layers' tilemaps, empty.
 * HOW: Takes 32 bytes filled with 0 from the program's memory and keeps their address.
 * WAITS: no.
 * Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
 */
void TitleTilemapInit(u16 a)
{
    u16 table = TitleMemoryTakeFilled(W(HI(a), 0), LAYERS * TILEMAP_BYTES);

    wr16(title_tilemaps, table);
}

/*
 * @routine E0:C6CB TitleTilemapFreeAll
 * WHAT IT DOES: Gives back all tilemaps and the table itself.
 * HOW: For each of the four layers the buffer goes back if there is one, and the video memory if its block
 * is not 0. The table's address is left as it was. Nothing in the program calls it.
 * WAITS: no.
 * Entry: X, which is not used. Exit: nothing.
 */
void TitleTilemapFreeAll(u16 unused)
{
    u16 layer = rd16(title_tilemaps);
    int i;

    (void)unused;
    if (layer == 0) {
        return;
    }
    for (i = 0; i < LAYERS; i++) {
        u16 buffer = rd16(TILEMAP_BUFFER + layer);
        u8 block;

        if (buffer != 0) {
            TitleMemoryGive(buffer);
        }
        block = rd8(TILEMAP_BLOCK + layer);
        if (block != 0) {
            (void)TitleVramGive(block);
        }
        layer = (u16)(layer + TILEMAP_BYTES);
    }
    TitleMemoryGive(rd16(title_tilemaps));
}

/*
 * @routine E0:C710 TitleTilemapOfLayer
 * WHAT IT DOES: Finds a layer's tilemap record.
 * HOW: The layer is in bits 2 and 3 of the number; the multiplier makes it times 8, with interrupts off.
 * WAITS: no.
 * Entry: the tilemap's number. Exit: the record's address in bank 7F.
 */
u16 TitleTilemapOfLayer(u8 number)
{
    u8 layer = number >> 2 & 3;
    u16 offset;

    wr16(WRMPYA, W(TILEMAP_BYTES, layer));
    offset = rd16(RDMPYL) & 0x00FF;
    return (u16)(offset + rd16(title_tilemaps));
}

/*
 * @routine E0:C73B TitleTilemapOfBuffer
 * WHAT IT DOES: Finds the tilemap record that a buffer belongs to.
 * HOW: Compares the four records' buffers with it.
 * WAITS: no.
 * Entry: the buffer's address in bank 7F. Exit: the record's address, or 0 if there is none.
 */
u16 TitleTilemapOfBuffer(u16 buffer)
{
    u16 layer = rd16(title_tilemaps);
    int i;

    for (i = 0; i < LAYERS; i++) {
        if (rd16(TILEMAP_BUFFER + layer) == buffer) {
            return layer;
        }
        layer = (u16)(layer + TILEMAP_BYTES);
    }
    return 0;
}

/* Sets the value of a screen register, to be written in the next vertical blank. */
static void set_register16(u16 number, u16 value)
{
    u16 copy = TitleRegisterTake(number).x;

    wr16(REGISTER_VALUE + copy, value);
    (void)TitleRegisterQueue(copy);
}

/*
 * @routine E0:C76D TitleTilemapOpen
 * WHAT IT DOES: Makes a layer's tilemap: a cleared buffer, a place in video memory, and the layer set to it
 * with its scroll at 0.
 * HOW: Bits 0 and 1 of the number are the layout as the hardware has it (one, two, two or four screens),
 * bits 2 and 3 the layer. The number without its low two bits is the owner's mark in the map of video
 * memory, and its high four bits how the blocks are to lie. The block, times 4, with the layout goes to
 * BGnSC. If no video memory is free, the $FF that says so is stored as the block all the same.
 * WAITS: no.
 * Entry: the number in the low byte. Exit: the buffer's address in bank 7F.
 */
u16 TitleTilemapOpen(u16 a)
{
    u8 number = LO(a), layout = number & 3, layer, block;
    u16 record = TitleTilemapOfLayer(number);
    u16 bytes, buffer, copy;

    if (layout == 0) {
        bytes = 0x0800;
    } else if (layout == 1 || layout == 2) {
        bytes = 0x1000;
    } else {
        bytes = 0x2000;
    }
    buffer = TitleMemoryTakeFilled(W(HI(record), 0), bytes);
    wr16(TILEMAP_BUFFER + record, buffer);
    wr16(TILEMAP_WORD_4 + record, 0);
    wr16(TILEMAP_WORD_6 + record, 0);
    wr8(TILEMAP_PAGES + record, HI(bytes));

    block = TitleVramTake(W(number & 0xFC, HI(bytes) >> 3));
    wr8(TILEMAP_BLOCK + record, block);

    layer = number >> 2 & 3;
    copy = TitleRegisterTake((u16)(layer + REG_BG1SC)).x;
    wr8(REGISTER_VALUE + copy, (u8)(block << 2) | layout);
    (void)TitleRegisterQueue(copy);
    set_register16((u16)(layer * 2 + REG_BG1HOFS), 0);
    set_register16((u16)(layer * 2 + REG_BG1VOFS), 0);
    return rd16(TILEMAP_BUFFER + record);
}

/*
 * @routine E0:C826 TitleTilemapClose
 * WHAT IT DOES: Gives back a tilemap's buffer and its video memory.
 * HOW: The record is found by the buffer; buffer, block and size become 0 in it.
 * WAITS: no.
 * Entry: the buffer's address in bank 7F. Exit: A, of which only the high byte means anything, as the video
 * memory's routine leaves it.
 */
u16 TitleTilemapClose(u16 buffer)
{
    u16 record = TitleTilemapOfBuffer(buffer);
    u16 held = rd16(TILEMAP_BUFFER + record);
    u16 block;

    wr16(TILEMAP_BUFFER + record, 0);
    TitleMemoryGive(held);
    block = rd16(TILEMAP_BLOCK + record);
    wr16(TILEMAP_BLOCK + record, 0);
    return TitleVramGive(block);
}

/*
 * @routine E0:C858 TitleTilemapLayerBuffer
 * WHAT IT DOES: Was meant to give the buffer of a layer's tilemap.
 * HOW: An original bug: it has the layer's record worked out but never moves its address to X, so what it
 * reads is the second word of whatever record the caller's X points to. The original leaves that word in X.
 * Nothing in the program calls it.
 * WAITS: no.
 * Entry: the tilemap's number, a record's address in bank 7F. Exit: nothing.
 */
void TitleTilemapLayerBuffer(u8 number, u16 record)
{
    (void)TitleTilemapOfLayer(number);
    (void)rd16(TILEMAP_BUFFER + record);
}

/*
 * @routine E0:C870 TitleTilemapSend
 * WHAT IT DOES: Has a tilemap's buffer copied to video memory in the next vertical blank.
 * HOW: Finds the record by the buffer, takes a transfer record of the video memory kind and fills it: the
 * block times $400 is the word address, the size in 256 bytes the length.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: the buffer's address in bank 7F. Exit: nothing.
 */
void TitleTilemapSend(u16 buffer)
{
    u16 record = TitleTilemapOfBuffer(buffer);
    u8 block = LO(rd16(TILEMAP_BLOCK + record));
    u8 pages = LO(rd16(TILEMAP_PAGES + record));
    u16 transfer = TitleTransferTake(TRANSFER_VRAM);

    wr16(TRANSFER_TO + transfer, (u16)(block << 10));
    wr16(TRANSFER_FROM + transfer, buffer);
    wr16(TRANSFER_BYTES + transfer, W(pages, 0));
    wr8(TRANSFER_BANK + transfer, 0x7F);
    (void)TitleTransferAsk(transfer);
}
