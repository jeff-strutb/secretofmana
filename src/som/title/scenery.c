/* The scenery: the packed picture behind the prologue, and the tilemap's last lines. */
#include "som.h"

/* A message between threads. */
#define MESSAGE_KIND (title_record_head + 3)
enum { KIND_LOADED = 2, KIND_DONE = 4 };

/* The packed picture in ROM, and the reader of its bits, 8 bytes in bank 7F. */
enum { PICTURE_BANK = VER(0xD2, 0xC7), PICTURE_AT = VER(0xE536, 0xC500), READER = 0x0080 };

/*
 * @routine E0:964B TitleSceneryInit
 * WHAT IT DOES: Gets the memory, the tilemap and the tables for unpacking the scenery.
 * HOW: One call after the other. Two of them are given an A whose high byte goes on to the memory routine,
 * which does not look at it.
 * WAITS: only as the routines called do.
 * Entry: nothing. Exit: nothing.
 */
void TitleSceneryInit(void)
{
    TitleSceneryLayTilemap();
    TitleBitsInit(0);
    TitleSceneryColorsInit(0);
    TitleSceneryLoadSteps();
}

/*
 * @routine E0:9660 TitleSceneryFree
 * WHAT IT DOES: Gives back all that TitleSceneryInit took.
 * HOW: The four counterparts, in the opposite order.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSceneryFree(void)
{
    TitleSceneryFreeSteps();
    TitleSceneryColorsFree();
    TitleBitsFree();
    TitleSceneryFreeTilemap();
}

/*
 * @routine E0:9675 TitleSceneryThreadEnd
 * WHAT IT DOES: What the scenery's thread does when it is ended: gives its memory back.
 * HOW: A frame later, so that nothing is still being sent from it. The table of threads names it.
 * WAITS: a frame.
 * Entry: nothing. Exit: nothing.
 */
void TitleSceneryThreadEnd(void)
{
    (void)TitleThreadWait(1);
    TitleSceneryFree();
}

/* Sends a message of a kind, waits for the answer and gives it back. `x` goes on to the message's taking. */
static void tell_and_wait(u16 kind, u16 thread, u16 x)
{
    u16 message = TitleMessageTake(x).x;
    struct r_a16_x16 answer;

    wr16(MESSAGE_KIND + message, kind);
    (void)TitleMessageSend(thread, message);
    answer = TitleMessageWait();
    (void)TitleMessageGive(answer.a, answer.x);
}

/*
 * @routine E0:968D TitleSceneryThread
 * WHAT IT DOES: The scenery's thread: unpacks the picture behind the prologue and shows it. The program
 * starts it from its table of threads.
 * HOW: The picture starts with a table for its packed bits, a word and three bytes for each entry; the
 * entries are one more than the word's high byte says. The reader is set behind them. The colors come
 * first, and once they are on their way the thread that started this one is told, with a message of kind
 * 2, and has to answer. Then the picture is unpacked line of blocks by line of blocks, a message of kind 4
 * says that it is done, and after the answer the memory goes back.
 * WAITS: for the two answers, and as the unpacking does.
 * Entry: nothing. Exit: nothing.
 */
void TitleSceneryThread(void)
{
    enum { ENTRY_BYTES = 3 };
    u8 parent = TitleThreadParent().a;
    u16 table, entries, thread;

    TitleSceneryInit();
    table = TitleBitsMakeTree(PICTURE_BANK, PICTURE_AT);
    thread = W(LO(table), parent); /* only the low byte is the thread's number */
    entries = (u16)(HI(table) + 1);
    TitleBitsOpen(PICTURE_BANK, READER, (u16)(entries * ENTRY_BYTES + PICTURE_AT));

    TitleSceneryReadColors(READER);
    TitleColorCubeFill();
    tell_and_wait(KIND_LOADED, thread, TitleScenerySendColors());
    tell_and_wait(KIND_DONE, thread, TitlePictureUnpack(thread, READER));
    TitleSceneryFree();
}

/*
 * @routine E0:9716 TitleTextTilemapTail
 * WHAT IT DOES: Fills the end of the intro's text tilemap and loads the colors of the sprites.
 * HOW: 192 bytes from $7E:5000 go to the given place. Of the sprite palettes eight are taken, so that the
 * last one is the one that gets its upper eight colors, from $7E:5140; the other seven are not given back.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: the place in bank 7F. Exit: nothing.
 */
void TitleTextTilemapTail(u16 to)
{
    enum { FROM = 0x5000, BYTES = 0x00C0, SPRITE_PALETTES = 8, COLORS_AT = 0x5140 };
    u16 palette = 0;
    int i;

    TitleMemoryCopyFar(to, 0x7F, FROM, 0x7E, BYTES);
    for (i = 0; i < 8; i++) {
        palette = TitlePaletteTake(SPRITE_PALETTES);
    }
    TitlePaletteLoad(W(0x7E, 0x87), palette, COLORS_AT);
    (void)TitlePaletteSend(palette);
}

/*
 * @routine E0:9763 TitleSceneryTilemapTail
 * WHAT IT DOES: Fills the part of the scenery's tilemap under the picture.
 * HOW: Copies 256 bytes, four lines, from $7E:50C0.
 * WAITS: no.
 * Entry: the place in bank 7F. Exit: nothing.
 */
void TitleSceneryTilemapTail(u16 to)
{
    enum { FROM = 0x50C0, BYTES = 0x0100 };

    TitleMemoryCopyFar(to, 0x7F, FROM, 0x7E, BYTES);
}

/*
 * @routine E0:991C TitleSceneryLoadSteps
 * WHAT IT DOES: Puts the steps, by which the numbers of a block are multiplied, where the unpacking wants
 * them.
 * HOW: Copies 64 bytes from bank 7E to $1D00 and sets a 0 behind them as their end.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSceneryLoadSteps(void)
{
    enum { STEPS_AT = 0x1D00, STEPS = 64, FROM = VER(0x5FCA, 0x5FDB) };

    TitleMemoryCopyFar(STEPS_AT, 0x00, FROM, 0x7E, STEPS);
    wr8(title_block_steps + 64, 0);
}

/*
 * @routine E0:994D TitleSceneryFreeSteps
 * WHAT IT DOES: Nothing: the counterpart of TitleSceneryLoadSteps, which took no memory.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSceneryFreeSteps(void)
{
}
