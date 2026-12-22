/* A picture on layer 3 with a moving part made of nine sprites: a thread of the title program. */
#include "som.h"

/* What the thread keeps, 24 bytes in bank 7F. */
#define PANEL_SPRITES title_record_head /* the nine sprites' addresses, a word each */
#define PANEL_FRAME   title_panel_frame
#define PANEL_DELAY   title_panel_delay
#define PANEL_PALETTE title_tile_groups
enum { PANEL_BYTES = 24, SPRITES = 9, FRAMES = 4 };

/* A sprite's record in bank 7F. */
#define SPRITE_PALETTE (title_record_head + 1)
#define SPRITE_Y       (title_record_head + 2)
#define SPRITE_Y_HIGH  (title_record_head + 3)
#define SPRITE_X       (title_record_head + 4)
#define SPRITE_TILE    (title_record_head + 6)

/* A transfer to be made in the vertical blank. */
#define TRANSFER_FROM  (title_record_head + 2)
#define TRANSFER_BANK  (title_record_head + 4)
#define TRANSFER_BYTES (title_record_head + 5)
#define TRANSFER_TO    (title_record_head + 10)
enum { TRANSFER_VRAM = 1 };

/* The program's own copy of a screen register, lent out by TitleRegisterTake and queued by TitleRegisterQueue. */
#define REGISTER_VALUE (title_record_head + 2)
enum { REG_BG3HOFS = 0x11, REG_BG3VOFS = 0x12 };

/*
 * @routine E0:B949 TitlePanelThread
 * WHAT IT DOES: The thread of the panel: draws it and then keeps its nine sprites moving.
 * HOW: One call after the other; the second does not come back. Nothing that was found starts it.
 * WAITS: for ever, frame by frame.
 * Entry: X, which is not used. Exit: none.
 */
void TitlePanelThread(u16 unused)
{
    (void)unused;
    TitlePanelRun(TitlePanelInit());
}

/*
 * @routine E0:B96B TitlePanelThreadEnd
 * WHAT IT DOES: Nothing. It lies where the other threads have the routine that is run when they are ended.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitlePanelThreadEnd(void)
{
}

/*
 * @routine E0:B97A TitlePanelInit
 * WHAT IT DOES: Draws the panel and makes its nine sprites.
 * HOW: Gets 24 bytes for the thread, a sprite palette with 15 colors from $7E:5180, and nine sprites. A
 * table of pairs, how far down and how far right, places them from line $86 and column $60. Only the first
 * sprite is asked for with priority group 9; an original slip leaves the low byte of the last sprite's
 * address in A for the others. If the routine that takes a sprite drops its caller, the original pulls a
 * return address out of its own variables and runs astray; here the routine ends.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: the address of the thread's 24 bytes.
 */
u16 TitlePanelInit(void)
{
    enum { SPRITE_PALETTES = 8, COLORS_AT = 0x5180, SPRITE_GROUP = 9, TOP = 0x86, LEFT = 0x60 };
    u16 panel, colors, place, a;
    u16 from = 0;
    u8 left = SPRITES, palette;

    TitlePanelDraw();
    panel = TitleMemoryTakeFilled(0x0000, PANEL_BYTES);
    colors = TitlePaletteTake(SPRITE_PALETTES);
    TitlePaletteLoad(W(0x7E, 0x1E), colors, COLORS_AT);
    a = TitlePaletteSend(colors);
    palette = LO(a);
    wr8(PANEL_PALETTE + panel, palette);

    a = W(HI(a), SPRITE_GROUP);
    place = panel;
    do {
        struct r_a16_x16_drop taken = TitleSpriteTake(a, place);
        u16 sprite = taken.x;

        if (taken.drop) {
            return sprite;
        }
        wr8(SPRITE_PALETTE + sprite, palette);
        wr8(SPRITE_Y_HIGH + sprite, 0);
        wr8(SPRITE_Y + sprite, (u8)(rd8(title_panel_sprite_places + from) + TOP));
        from = (u16)(from + 1);
        wr16(SPRITE_X + sprite, (u16)(rd8(title_panel_sprite_places + from) + LEFT));
        from = (u16)(from + 1);
        wr16(PANEL_SPRITES + place, sprite);
        place = (u16)(place + 2);
        a = sprite;
        left--;
    } while (left != 0);
    return panel;
}

/*
 * @routine E0:BA01 TitlePanelRun
 * WHAT IT DOES: Keeps the panel's sprites moving.
 * HOW: A step, then the wait the step has asked for, over and over.
 * WAITS: for ever, 8 or 16 frames each time round.
 * Entry: the address of the thread's 24 bytes. Exit: none.
 */
void TitlePanelRun(u16 panel)
{
    for (;;) {
        TitlePanelStep(panel);
        (void)TitleThreadWait(rd16(PANEL_DELAY + panel));
    }
}

/*
 * @routine E0:BA1C TitlePanelRunTail
 * WHAT IT DOES: Nothing: the end of TitlePanelRun, which its endless loop never reaches.
 * HOW: The original pulls the saved registers here and returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitlePanelRunTail(void)
{
}

/*
 * @routine E0:BA21 TitlePanelStep
 * WHAT IT DOES: Shows the next of the four frames of the panel's sprites.
 * HOW: After the last frame it starts again and lets chance choose how fast the next round goes: 8 frames
 * a step in one of four cases, else 16. A table gives each frame's first tile; the nine sprites have tiles
 * that follow each other.
 * WAITS: no.
 * Entry: the address of the thread's 24 bytes. Exit: nothing.
 */
void TitlePanelStep(u16 panel)
{
    enum { CHANCES = 4, FAST = 8, SLOW = 16 };
    u16 frame = (u16)(rd16(PANEL_FRAME + panel) + 1);
    u16 tile, place;
    int i;

    if (frame >= FRAMES) {
        u16 chance = TitleRandomBelow(CHANCES, panel).a;

        wr16(PANEL_DELAY + panel, chance == 0 ? FAST : SLOW);
        frame = 0;
    }
    wr16(PANEL_FRAME + panel, frame);
    tile = rd16(title_panel_frame_tiles + frame) & 0x00FF;
    place = panel;
    for (i = 0; i < SPRITES; i++) {
        u16 sprite = rd16(PANEL_SPRITES + place);

        wr16(SPRITE_TILE + sprite, tile);
        (void)TitleSpriteDraw(sprite);
        tile = (u16)(tile + 1);
        place = (u16)(place + 2);
    }
}

/* Has 4 KB of tiles from bank 7E copied to video memory in the next vertical blank. */
static void send_tiles(u16 from, u16 to)
{
    u16 transfer = TitleTransferTake(TRANSFER_VRAM);

    wr16(TRANSFER_TO + transfer, to);
    wr16(TRANSFER_FROM + transfer, from);
    wr16(TRANSFER_BYTES + transfer, 0x1000);
    wr8(TRANSFER_BANK + transfer, 0x7E);
    (void)TitleTransferAsk(transfer);
}

/* Sets the value of a screen register, to be written in the next vertical blank. */
static void set_register16(u16 number, u16 value)
{
    u16 copy = TitleRegisterTake(number).x;

    wr16(REGISTER_VALUE + copy, value);
    (void)TitleRegisterQueue(copy);
}

/*
 * @routine E0:BA7F TitlePanelDraw
 * WHAT IT DOES: Puts the panel's picture on layer 3.
 * HOW: 512 tiles from $7E:2000 go to video memory and three colors from $7E:5150 to a free palette. The
 * tilemap is two screens wide. Its first 14 lines have 32 tiles each: 16 that go on from line to line, and
 * beside them the 16 that lie 256 tiles further on. The rest is tile $10F. The layer is moved so that the
 * picture begins 56 lines down.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: nothing.
 */
void TitlePanelDraw(void)
{
    enum { TILES = 512, TILES_AT = 0x2000, COLORS_AT = 0x5150, LINES = 14, HALF = 16, EMPTY = 0x210F };
    enum { REST = (0x1000 - LINES * HALF * 4) / 2 };
    u16 vram = TitleTilesOpen(0x0049, TILES).x;
    u16 palette, buffer, to, tile;
    int line, i;

    send_tiles(TILES_AT, vram);
    send_tiles(TILES_AT + 0x1000, (u16)(vram + 0x0800));

    palette = TitlePaletteTake(0);
    TitlePaletteLoad(W(0x7E, 0x12), palette, COLORS_AT);
    tile = W((u8)(LO(TitlePaletteSend(palette)) << 2) | 0x20, 0);

    buffer = TitleTilemapOpen(0x0019);
    to = buffer;
    for (line = 0; line < LINES; line++) {
        for (i = 0; i < HALF; i++) {
            wr16(title_record_head + to, tile);
            tile ^= 0x0100;
            wr16(title_area_number_2 + to, tile);
            tile ^= 0x0100;
            to = (u16)(to + 2);
            tile = (u16)(tile + 1);
        }
        to = (u16)(to + HALF * 2);
    }
    for (i = 0; i < REST; i++) {
        wr16(title_record_head + to, EMPTY);
        to = (u16)(to + 2);
    }
    TitleTilemapSend(buffer);

    set_register16(REG_BG3VOFS, (u16)-56);
    set_register16(REG_BG3HOFS, 0);
}
