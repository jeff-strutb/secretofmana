/* Whole screens of the title program: the picture, the intro's text screens, and what goes with them. */
#include "som.h"

/* The program's own copy of a screen register, lent out by TitleRegisterTake and queued by TitleRegisterQueue. */
#define REGISTER_VALUE (title_record_head + 2)
enum {
    REG_INIDISP = 0x00, REG_BGMODE = 0x05, REG_TM = 0x2C,
    REG_CGWSEL = 0x30, REG_CGADSUB = 0x31, REG_COLDATA = 0x32
};

/* A transfer to be made in the vertical blank. */
#define TRANSFER_FROM  (title_record_head + 2)
#define TRANSFER_BANK  (title_record_head + 4)
#define TRANSFER_BYTES (title_record_head + 5)
#define TRANSFER_TO    (title_record_head + 10)
enum { TRANSFER_VRAM = 1 };

/* A screen's text: 29 lines of 32 tile numbers. */
enum { LINES = 29, COLUMNS = 32 };

/* Sets the value of a screen register, to be written in the next vertical blank. */
static void set_register(u8 number, u8 value)
{
    u16 copy = TitleRegisterTake(number).x;

    wr8(REGISTER_VALUE + copy, value);
    (void)TitleRegisterQueue(copy);
}

/* Lays a screen of tile numbers into a tilemap's buffer, each with the same high byte. */
static void lay_screen(u32 screens, u16 from, u16 buffer, u8 attributes)
{
    int line, column;

    for (line = 0; line < LINES; line++) {
        for (column = 0; column < COLUMNS; column++) {
            wr8(title_record_head + buffer, rd8(screens + from));
            from = (u16)(from + 1);
            buffer = (u16)(buffer + 1);
            wr8(title_record_head + buffer, attributes);
            buffer = (u16)(buffer + 1);
        }
    }
}

/*
 * @routine E0:CA41 TitlePictureThread
 * WHAT IT DOES: The thread that puts up the picture on layer 1 and lets it come out of the dark. The program
 * starts it from its table of threads.
 * HOW: Draws it, then stays in TitlePictureLighten for good.
 * WAITS: for ever, frame by frame.
 * Entry: nothing. Exit: none.
 */
void TitlePictureThread(void)
{
    TitlePictureStart();
    TitlePictureLighten();
}

/*
 * @routine E0:CA56 TitlePictureThreadEnd
 * WHAT IT DOES: What the picture's thread does when it is ended: nothing.
 * HOW: Returns. The table of threads names it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitlePictureThreadEnd(void)
{
}

/*
 * @routine E0:CA65 TitlePictureDraw
 * WHAT IT DOES: Loads the picture's tiles and colors and lays its tilemap on layer 1.
 * HOW: 17 tiles from $7E:57C0 go to video memory, 15 colors from $7E:51A0 to a free palette, and the 29 lines
 * of tile numbers become a tilemap with that palette and priority.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: nothing.
 */
void TitlePictureDraw(void)
{
    enum { TILES = 17, TILES_AT = 0x57C0, TILE_BYTES = 32, COLORS_AT = 0x51A0 };
    u16 vram = TitleTilesOpen(0x0042, TILES).x;
    u16 transfer = TitleTransferTake(TRANSFER_VRAM);
    u16 palette, buffer;
    u8 attributes;

    wr16(TRANSFER_TO + transfer, vram);
    wr16(TRANSFER_FROM + transfer, TILES_AT);
    wr16(TRANSFER_BYTES + transfer, TILES * TILE_BYTES);
    wr8(TRANSFER_BANK + transfer, 0x7E);
    (void)TitleTransferAsk(transfer);

    palette = TitlePaletteTake(0);
    TitlePaletteLoad(W(0x7E, 0x1E), palette, COLORS_AT);
    attributes = (u8)(LO(TitlePaletteSend(palette)) << 2) | 0x20;

    buffer = TitleTilemapOpen(0x0010);
    lay_screen(title_picture_screen, 0, buffer, attributes);
    TitleTilemapSend(buffer);
}

/*
 * @routine E0:CAF8 TitlePictureStart
 * WHAT IT DOES: Draws the picture and makes it black.
 * HOW: Color math takes the fixed color, all of it, away from layer 1.
 * WAITS: only as TitlePictureDraw does.
 * Entry: nothing. Exit: nothing.
 */
void TitlePictureStart(void)
{
    TitlePictureDraw();
    set_register(REG_CGWSEL, 0x00);
    set_register(REG_CGADSUB, 0x81);
    set_register(REG_COLDATA, 0xFF);
}

/*
 * @routine E0:CB2B TitlePictureLighten
 * WHAT IT DOES: Lets the picture come out of the dark after six seconds.
 * HOW: Waits 360 frames, then every fourth frame takes one step off the fixed color that is taken away, down
 * to none. It never ends: once the color is 0 it goes on looking.
 * WAITS: for ever, 4 frames each time round.
 * Entry: nothing. Exit: none.
 */
void TitlePictureLighten(void)
{
    (void)TitleThreadWait(360);
    for (;;) {
        u16 copy = TitleRegisterTake(REG_COLDATA).x;
        u8 dark = rd8(REGISTER_VALUE + copy) & 0x1F;

        if (dark != 0) {
            wr8(REGISTER_VALUE + copy, (u8)(dark - 1) | 0xE0);
        }
        (void)TitleRegisterQueue(copy);
        (void)TitleThreadWait(4);
    }
}

/*
 * @routine E0:CB54 TitlePictureLightenTail
 * WHAT IT DOES: Nothing: the end of TitlePictureLighten, which its endless loop never reaches.
 * HOW: The original pulls the saved registers here and returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitlePictureLightenTail(void)
{
}

/*
 * @routine E0:CD82 TitleIntroShowScreen
 * WHAT IT DOES: Puts one of the intro's two text screens on layer 1.
 * HOW: Lays its 29 lines into the tilemap's buffer and has that sent to video memory. The first is the logo
 * with the copyright lines, the second the presenter's name.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: the screen's offset from the first one, 0 or $3A0. Exit: nothing.
 */
void TitleIntroShowScreen(u16 screen)
{
    u8 attributes = rd8(title_intro_attributes);
    u16 buffer = rd16(title_intro_buffer);

    lay_screen(title_intro_screens, screen, buffer, attributes);
    TitleTilemapSend(rd16(title_intro_buffer));
}

/*
 * @routine E0:CDBF TitleIntroScreenInit
 * WHAT IT DOES: Gets the intro's text layer ready: letters, colors, tilemap, screen mode, and the memory for
 * the table of the picture's band.
 * HOW: 128 tiles from $7E:4000 go to video memory, 14 colors from $7E:5120 to a free palette. The tilemap is
 * layer 2's; TitleTextTilemapTail puts 192 more bytes behind its 29 lines and loads the sprites' colors. Layer 2 is
 * switched on and the screen mode set to 3.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: nothing.
 */
void TitleIntroScreenInit(void)
{
    enum { TILES = 128, TILES_AT = 0x4000, TILE_BYTES = 32, COLORS_AT = 0x5120, BAND_TABLE_BYTES = 9 };
    u16 a = TitleTilesOpen(0x0046, TILES).a;
    u16 vram = TitleTileTake(W(HI(a), 0x46));
    u16 transfer, palette, copy;
    u8 layers;

    wr16(title_intro_tiles, vram);
    transfer = TitleTransferTake(TRANSFER_VRAM);
    wr16(TRANSFER_FROM + transfer, TILES_AT);
    wr16(TRANSFER_TO + transfer, rd16(title_intro_tiles));
    wr16(TRANSFER_BYTES + transfer, TILES * TILE_BYTES);
    wr8(TRANSFER_BANK + transfer, 0x7E);
    (void)TitleTransferAsk(transfer);

    palette = TitlePaletteTake(0);
    wr16(title_intro_palette, palette);
    TitlePaletteLoad(W(0x7E, 0x1D), palette, COLORS_AT);
    wr8(title_intro_attributes, (u8)(LO(TitlePaletteSend(rd16(title_intro_palette))) << 2) | 0x20);

    wr16(title_intro_buffer, TitleTilemapOpen(0x0014));
    TitleTextTilemapTail((u16)(rd16(title_intro_buffer) + 0x0740));

    copy = TitleRegisterTake(REG_TM).x;
    layers = rd8(REGISTER_VALUE + copy) | 0x02;
    wr8(REGISTER_VALUE + copy, layers);
    (void)TitleRegisterQueue(copy);
    set_register(REG_BGMODE, 0x03);

    wr16(title_intro_band, TitleMemoryTakeFilled(0x0000, BAND_TABLE_BYTES));
}

/*
 * @routine E0:CE62 TitleIntroNothing
 * WHAT IT DOES: Nothing.
 * HOW: Returns. The intro's thread calls it after the screen is ready.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleIntroNothing(void)
{
}

/*
 * @routine E0:D445 TitleIntroCheckConsole
 * WHAT IT DOES: On a 50 Hz console, says that the game is not made for it and stops there.
 * HOW: Bit 4 of STAT78 tells. The screen goes to full brightness, TitleNoticeWrongConsole writes the three lines, and an
 * endless loop follows; the interrupts still put the text on the screen.
 * WAITS: for ever on a 50 Hz console, else no.
 * Entry: nothing. Exit: nothing.
 */
void TitleIntroCheckConsole(void)
{
    if ((rd8(STAT78) & 0x10) != 0) {
        set_register(REG_INIDISP, 0x0F);
        TitleNoticeWrongConsole(rd16(title_intro_buffer));
        TitleTilemapSend(rd16(title_intro_buffer));
        for (;;) {
        }
    }
}

/*
 * @routine E0:D52F TitleIntroAdapterLine
 * WHAT IT DOES: Shows or takes away the line about an error of the multi player adapter.
 * HOW: TitleNoticeAdapter writes it, or a blank one, into the text layer's buffer, which is then sent to video memory.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: anything but 0 to show it, 0 to take it away. Exit: nothing.
 */
void TitleIntroAdapterLine(u8 shown)
{
    TitleNoticeAdapter(shown, rd16(title_intro_buffer));
    TitleTilemapSend(rd16(title_intro_buffer));
}
