/* A sky with blinking sprites: a scene of its own, a thread in the program's table. */
#include "som.h"

/* The program's own copy of a screen register, lent out by TitleRegisterTake and queued by TitleRegisterQueue. */
#define REGISTER_VALUE (title_record_head + 2)
enum { REG_INIDISP = 0x00, REG_BGMODE = 0x05, REG_TM = 0x2C, FULL_BRIGHT = 0x0F };

/* A transfer. */
#define TRANSFER_MODE     title_record_head
#define TRANSFER_REGISTER (title_record_head + 1)
#define TRANSFER_FROM     (title_record_head + 2)
#define TRANSFER_BANK     (title_record_head + 4)
#define TRANSFER_BYTES    (title_record_head + 5)
#define TRANSFER_TO       (title_record_head + 10)
enum { TRANSFER_VRAM = 1, TRANSFER_BY_LINE = 5 };

/* A sprite's record in bank 7F. */
#define SPRITE_FLIP   title_record_head /* and the palette in its high byte */
#define SPRITE_Y      (title_record_head + 2)
#define SPRITE_Y_HIGH (title_record_head + 3) /* 1 takes the sprite off the screen */
#define SPRITE_X      (title_record_head + 4)
#define SPRITE_TILE   (title_record_head + 6)
enum { SPRITE_GROUP = 0x0B, STARS = 16, FIGURE_SPRITES = 4, SKY_TOP = 0x38 };

/* Threads, by their entries in bank 7E's table. */
enum {
    THREAD_PASSING = VER(0x6014, 0x6025),
    THREAD_BESIDE = VER(0x601E, 0x602F),
    THREAD_PICTURE = VER(0x60BE, 0x60CF)
};

/* Sets the value of a screen register, to be written in the next vertical blank. Hands back where the
   program's copy of it is. */
static u16 set_register16(u16 number, u16 value)
{
    u16 copy = TitleRegisterTake(number).x;

    wr16(REGISTER_VALUE + copy, value);
    (void)TitleRegisterQueue(copy);
    return copy;
}

/*
 * @routine E0:934F TitleSkyThread
 * WHAT IT DOES: The thread of the sky: builds it and then keeps it blinking. It stands in the program's
 * table of threads.
 * HOW: One call after the other; the second does not come back.
 * WAITS: for ever, frame by frame.
 * Entry: nothing. Exit: none.
 */
void TitleSkyThread(void)
{
    TitleSkyBlink(TitleSkyBuild());
}

/*
 * @routine E0:9364 TitleSkyThreadEnd
 * WHAT IT DOES: What the sky's thread does when it is ended: nothing.
 * HOW: Returns. The table of threads names it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSkyThreadEnd(void)
{
}

/*
 * @routine E0:9373 TitleSkyFigure
 * WHAT IT DOES: Puts one of three figures of four sprites at the right side of the sky.
 * HOW: Chance chooses the figure. A table has twelve bytes for each: down, right, and the tile with its
 * flips, for each sprite. The addresses of the sprites are kept in a list. If the routine that takes a
 * sprite drops its caller, this one ends too.
 * WAITS: no.
 * Entry: X, which goes on to the random numbers. Exit: nothing.
 */
void TitleSkyFigure(u16 x)
{
    enum { FIGURES = 3, FIGURE_BYTES = 12 };
    u16 list = rd16(title_sky_figure);
    struct r_a16_x16 chance = TitleRandomBelow(FIGURES, x);
    u16 from = (u16)(chance.a * FIGURE_BYTES);
    int i;

    x = chance.x;
    for (i = 0; i < FIGURE_SPRITES; i++) {
        struct r_a16_x16_drop taken = TitleSpriteTake(SPRITE_GROUP, x);
        u16 sprite = taken.x;
        u8 tile, flips;

        if (taken.drop) {
            return;
        }
        wr16(title_record_head + list, sprite);
        list = (u16)(list + 2);
        wr16(SPRITE_FLIP + sprite, 0);
        wr16(SPRITE_Y + sprite, 0);
        wr16(SPRITE_X + sprite, 0);
        wr16(SPRITE_TILE + sprite, 0);
        wr8(SPRITE_Y + sprite, (u8)(rd8(title_sky_figures + from) + SKY_TOP));
        from = (u16)(from + 1);
        wr8(SPRITE_X + sprite, rd8(title_sky_figures + from));
        from = (u16)(from + 1);
        tile = rd8(title_sky_figures + from) & 0x3F;
        wr8(SPRITE_TILE + sprite, tile);
        flips = rd8(title_sky_figures + from) & 0xC0;
        wr8(SPRITE_FLIP + sprite, flips);
        from = (u16)(from + 1);
        x = TitleSpriteDraw(sprite).x;
    }
}

/*
 * @routine E0:93F4 TitleSkyLoadSprites
 * WHAT IT DOES: Loads the tiles and colors of the sky's sprites and gets memory for the lists of them.
 * HOW: 46 tiles from $7E:5200 go to video memory, 15 colors from $7E:5160 to a free sprite palette. The
 * lists are 32 bytes for the blinking sprites and 8 for the figure, taken as 0.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: the address of the second list.
 */
u16 TitleSkyLoadSprites(void)
{
    enum { TILES = 46, TILES_AT = 0x5200, TILE_BYTES = 32, COLORS_AT = 0x5160, SPRITE_PALETTES = 8 };
    u16 vram = TitleTilesOpen(0x0082, TILES).x;
    u16 transfer = TitleTransferTake(TRANSFER_VRAM);
    u16 palette, list;

    wr16(TRANSFER_TO + transfer, vram);
    wr16(TRANSFER_FROM + transfer, TILES_AT);
    wr16(TRANSFER_BYTES + transfer, TILES * TILE_BYTES);
    wr8(TRANSFER_BANK + transfer, 0x7E);
    (void)TitleTransferAsk(transfer);

    palette = TitlePaletteTake(SPRITE_PALETTES);
    TitlePaletteLoad(W(0x7E, 0x1E), palette, COLORS_AT);
    (void)TitlePaletteSend(palette);

    wr16(title_sky_stars, TitleMemoryTakeFilled(0x0000, STARS * 2));
    list = TitleMemoryTakeFilled(0x0000, FIGURE_SPRITES * 2);
    wr16(title_sky_figure, list);
    return list;
}

/*
 * @routine E0:945D TitleSkyStars
 * WHAT IT DOES: Strews the sky's sixteen small sprites over it.
 * HOW: Chance gives each its place, any column and one of 104 lines from line 56 on, and one of four
 * tiles. Their addresses fill the list from its end. If the routine that takes a sprite drops its caller,
 * this one ends too.
 * WAITS: no.
 * Entry: X, which goes on to the routine that takes a sprite. Exit: the list's address.
 */
u16 TitleSkyStars(u16 x)
{
    enum { LINES = 0x68, FIRST_TILE = 0x1C, TILES = 4 };
    u16 left;

    for (left = STARS; left != 0; left--) {
        struct r_a16_x16_drop taken = TitleSpriteTake(SPRITE_GROUP, x);
        u16 star = taken.x;

        if (taken.drop) {
            return star;
        }
        wr16(SPRITE_X + star, TitleRandomBelow(0x0000, star).a);
        wr16(SPRITE_Y + star, (u16)(TitleRandomBelow(LINES, star).a + SKY_TOP));
        wr16(SPRITE_TILE + star, (u16)(TitleRandomBelow(TILES, star).a + FIRST_TILE));
        wr16(SPRITE_FLIP + star, 0);
        (void)TitleSpriteDraw(star);
        x = (u16)((left - 1) * 2 + rd16(title_sky_stars));
        wr16(title_record_head + x, star);
    }
    return x;
}

/*
 * @routine E0:94BF TitleSkyBackdrop
 * WHAT IT DOES: Colors the sky in sixteen bands from top to bottom.
 * HOW: Two transfers line by line: one sets the color's number, always 0, the other its value. A table in
 * bank 7E has pairs of a number of lines and the 0, and is sent as it is; from it and the sixteen colors
 * at $7E:51C0 a second table is made in memory taken for it, three bytes a band. The transfers are asked
 * for with interrupts off.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: nothing.
 */
void TitleSkyBackdrop(void)
{
    enum {
        BANDS = 16, TABLE_BYTES = BANDS * 3 + 1, LINES_AT = VER(0x5ECD, 0x5EDE), COLORS_AT = 0x51C0,
        ONE_BYTE = 0, TO_CGADD = 0x21, TWICE_ONE_REGISTER = 2, TO_CGDATA = 0x22
    };
    u16 table = TitleMemoryTake(TABLE_BYTES);
    u16 to = table;
    u16 transfer;
    u16 band;

    for (band = 0; band < BANDS; band++) {
        wr8(title_record_head + to, rd8(AT(0x7E, LINES_AT) + band * 2u));
        wr16(title_record_head + 1 + to, rd16(AT(0x7E, COLORS_AT) + band * 2u));
        to = (u16)(to + 3);
    }
    wr8(title_record_head + to, 0);

    transfer = TitleTransferTake(TRANSFER_BY_LINE);
    wr8(TRANSFER_MODE + transfer, TWICE_ONE_REGISTER);
    wr8(TRANSFER_REGISTER + transfer, TO_CGDATA);
    wr8(TRANSFER_BANK + transfer, 0x7F);
    wr16(TRANSFER_FROM + transfer, table);
    (void)TitleTransferAsk(transfer);

    transfer = TitleTransferTake(TRANSFER_BY_LINE);
    wr16(TRANSFER_FROM + transfer, LINES_AT);
    wr8(TRANSFER_MODE + transfer, ONE_BYTE);
    wr8(TRANSFER_REGISTER + transfer, TO_CGADD);
    wr8(TRANSFER_BANK + transfer, 0x7E);
    (void)TitleTransferAsk(transfer);
}

/*
 * @routine E0:9558 TitleSkyBuild
 * WHAT IT DOES: Builds the sky: the sprites, the bands of color, and two more threads.
 * HOW: After the sky's own parts it starts one thread, waits a frame and starts the one that draws the
 * picture on layer 1. Then screen mode 1 with layer 3 in front, and layers 1 and 3 and the sprites are
 * switched on.
 * WAITS: for one frame, and for a transfer record if all are in use.
 * Entry: nothing. Exit: the address of the program's copy of the last register.
 */
u16 TitleSkyBuild(void)
{
    u16 x;

    TitleSpriteInit(0x0B01);
    TitleScreenAreaSet(0x0000, 0x0100, 0x00E0);
    TitleSkyBackdrop();
    x = TitleSkyLoadSprites();
    x = TitleSkyStars(x);
    TitleSkyFigure(x);
    (void)TitleThreadStart(0x007E, THREAD_BESIDE);
    (void)TitleThreadWait(1);
    (void)TitleThreadStart(0x007E, THREAD_PICTURE);
    (void)set_register16(REG_BGMODE, 0x0009);
    return set_register16(REG_TM, 0x0015);
}

/*
 * @routine E0:95C0 TitleSkyFadeIn
 * WHAT IT DOES: Brings the screen up to full brightness.
 * HOW: A step every fourth frame. If it is bright already, the copy of the register that it was lent is
 * not queued.
 * WAITS: 4 frames a step.
 * Entry: nothing. Exit: nothing.
 */
void TitleSkyFadeIn(void)
{
    u8 brightness;

    do {
        u16 a = TitleThreadWait(4).a;
        u16 copy = TitleRegisterTake(W(HI(a), REG_INIDISP)).x;

        brightness = rd8(REGISTER_VALUE + copy);
        if (brightness >= FULL_BRIGHT) {
            return;
        }
        brightness++;
        wr8(REGISTER_VALUE + copy, brightness);
        (void)TitleRegisterQueue(copy);
    } while (brightness < FULL_BRIGHT);
}

/*
 * @routine E0:95E8 TitleSkyBlink
 * WHAT IT DOES: Fades the sky in and then lets its small sprites blink for good.
 * HOW: Each frame the sprite that was hidden the last time comes back. Then a random number of 256: 0 to
 * 15 hides that sprite for a frame, by the high byte of its line; 16 starts, one time in eight, a thread
 * with a sprite of its own.
 * WAITS: for ever, a frame each time round.
 * Entry: X, which is not used. Exit: none.
 */
void TitleSkyBlink(u16 unused)
{
    u16 hidden = 0;

    (void)unused;
    TitleSkyFadeIn();
    for (;;) {
        u16 x = TitleThreadWait(1).x;
        struct r_a16_x16 chance;
        u8 number;

        if (hidden != 0) {
            wr8(SPRITE_Y_HIGH + hidden, 0);
            x = TitleSpriteDraw(hidden).x;
            hidden = 0;
        }
        chance = TitleRandomBelow(0x0000, x);
        number = LO(chance.a);
        if (number < STARS) {
            u16 place = (u16)(number * 2 + rd16(title_sky_stars));

            hidden = rd16(title_record_head + place);
            wr8(SPRITE_Y_HIGH + hidden, 1);
            (void)TitleSpriteDraw(hidden);
        } else if (number == STARS) {
            chance = TitleRandomBelow(8, chance.x);
            if (LO(chance.a) == 0) {
                (void)TitleThreadStart(W(HI(chance.a), 0x7E), THREAD_PASSING);
            }
        }
    }
}

/*
 * @routine E0:9646 TitleSkyBlinkTail
 * WHAT IT DOES: Nothing: the end of TitleSkyBlink, which its endless loop never reaches.
 * HOW: The original pulls the saved registers here and returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSkyBlinkTail(void)
{
}
