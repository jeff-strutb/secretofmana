/* From the field into the ring menu and back: palettes and sprite colours kept meanwhile. */
#include "som.h"

/* Asks the vertical blank for something by setting bits of $EC and waits until it
   has cleared them. */
static void ask_blank(u8 bits)
{
    wr8(blank_wanted, bits);
    while ((rd8(blank_wanted) & bits) != 0) {
    }
}

/*
 * @routine C1:CAE7 ScreenRunEffect
 * WHAT IT DOES: Runs the effect program for an object while the field stands still.
 * HOW: Makes the sprite list once more without the first sprites, waits for the
 * vertical blank, runs the program, clears the sprite list and asks the vertical
 * blank for the second part. Nothing found calls it.
 * WAITS: for the vertical blank, twice: bit 0 of $EC, then bit 1.
 * Entry: the record's offset. Exit: nothing.
 */
void ScreenRunEffect(u16 object)
{
    ObjectDrawForMenuFar();
    ask_blank(1);
    SpriteDoorRunParts(object);
    (void)SpriteTableClearFar();
    ask_blank(2);
}

/*
 * @routine C1:CB38 MenuOpenRing
 * WHAT IT DOES: Opens the ring menu from the field and carries out what was chosen there.
 * HOW: Keeps the palettes and moves the sprites to plain colours, waits for the
 * vertical blank, and runs the menu for the player whose number is at $99. The
 * exchanged palette block that $2A tells of is put back for the menu's time and
 * brought in again behind it. The palettes come back and the choice is dealt with.
 * WAITS: for the vertical blank before and after (bits of $EC), and as the menu does.
 * Entry: the two values the menu is given, kept at $10 and $12. Exit: nothing.
 */
void MenuOpenRing(u16 for_x, u16 for_y)
{
    wr16(work_a, for_x);
    wr16(work_c, for_y);
    ScreenKeepColoursFar();
    ask_blank(1);

    u8 exchanged = rd8(colour_shift_mode);
    ScreenColoursExchange();
    wr8(colour_shift_mode, 0);
    for_x = rd16(work_a);
    for_y = rd16(work_c);
    RingDoorOpen(rd8(object_tiles_flip + 1), for_x, for_y);
    wr8(blank_wanted, 0);
    wr8(colour_shift_mode, exchanged);
    ScreenColoursExchange();
    ScreenSpriteColoursBack();
    MenuActionStart();
    ask_blank(6);
}

/*
 * @routine C1:CB82 ScreenKeepColoursFar
 * WHAT IT DOES: Keeps the sprite palettes before a menu, for a caller with another data bank.
 * HOW: Sets the data bank to that of work RAM and goes on into ScreenKeepColours.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenKeepColoursFar(void)
{
    ScreenKeepColours();
}

/*
 * @routine C1:CB88 ScreenKeepColours
 * WHAT IT DOES: Keeps the sprite palettes and gives the sprites on the screen the ones the menu leaves alone.
 * HOW: Goes through sprites 64 to 127 of the list. Bit 3 of $99, moved to the
 * top of the word at $00, says which half is wanted: with it set, sprites with
 * palettes 0 to 3 get 4; without it, those with 4 to 7 get 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenKeepColours(void)
{
    enum { FIRST = 0x100, END = 0x200, SPRITE = 4, PALETTE = 0x0E00, PALETTE_4 = 0x0800 };

    ScreenSpriteColoursKeep();
    wr16(scratch_a, (u16)(rd16(object_tiles_flip) << 4));
    for (u16 sprite = FIRST; sprite < END; sprite += SPRITE) {
        u16 palette = rd16(sprite_table + 2 + sprite) & PALETTE;
        if (rd16(scratch_a) & 0x8000) {
            if (palette < PALETTE_4) {
                u16 look = (u16)(rd16(sprite_table + 2 + sprite) & ~PALETTE);
                wr16(sprite_table + 2 + sprite, look | PALETTE_4);
            }
        } else if (palette >= PALETTE_4) {
            u16 look = (u16)(rd16(sprite_table + 2 + sprite) & ~PALETTE);
            wr16(sprite_table + 2 + sprite, look);
        }
    }
}
