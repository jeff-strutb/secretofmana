/* The characters and helpers shown as sprites on the menu screens, and their graphics. */
#include "som.h"

/* The figures the menus can show; the low two bits pick the picture, the whole number the place. */
enum {
    NAMING_FIRST = 0,
    SAVE_FIRST = 4,
    GRID_FIRST = 8,
    HIDDEN_LINE = 0xF8
};

/*
 * @routine C7:5217 MenuShowMember
 * WHAT IT DOES: Shows the character the screen is about.
 * HOW: Goes through a table of three routines by the character's number.
 * WAITS: no.
 * Entry: nothing. Exit: the routine's Y.
 */
u16 MenuShowMember(void)
{
    return MenuShowNamingTable((u8)(rd8(menu_member) << 1));
}

/*
 * @routine C7:5DF9 MenuLoadSpriteGraphics
 * WHAT IT DOES: Sends the menus' sprite graphics and colors.
 * HOW: Three pieces of $100 bytes from banks D5 and D6 go to video memory from $4300 on. Screen
 * kind 7 adds $200 bytes of its own and 64 colors from $C0 on. Then three sets of 16 colors go
 * to $90 and up: the first color of each set is filled with whatever the original has in A, $C8
 * and then the count of sets left, and is never seen, as color 0 is clear.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuLoadSpriteGraphics(void)
{
    enum { OWN_GRAPHICS_SCREEN = 7, OWN_COLOR_BYTES = 0x80, SET_BYTES = 30 };
    u16 from;
    u8 junk;

    wr16(VMADDL, 0x4300);
    wr16(menu_dma_source, 0x0000);
    wr16(menu_dma_bytes, 0x0100);
    MenuSendVramFromBankFar(0xD5);
    wr16(menu_dma_source, 0x8000);
    MenuSendVramFromBankFar(0xD5);
    wr16(menu_dma_source, 0x0000);
    MenuSendVramFromBankFar(0xD6);

    if (rd8(menu_screen) == OWN_GRAPHICS_SCREEN) {
        wr16(menu_dma_bytes, 0x0200);
        wr16(menu_dma_source, VER(0xFE00, 0x4E00));
        MenuSendVramFromBankFar(VER(0xCC, 0xC1));
        wr8(CGADD, 0xC0);
        for (from = 0; from < OWN_COLOR_BYTES; from++) {
            wr8(CGDATA, rd8(status_sprite_colours + from));
        }
    }

    wr8(menu_count_rows, 3);
    wr8(CGADD, 0x90);
    from = 0x0F00;
    junk = 0xC8;
    do {
        u8 left;

        wr8(CGDATA, junk);
        wr8(CGDATA, junk);
        for (left = SET_BYTES; left != 0; left--) {
            wr8(CGDATA, rd8(object_colour_sets + from));
            from++;
        }
        junk = (u8)(rd8(menu_count_rows) - 1);
        wr8(menu_count_rows, junk);
    } while (junk != 0);
}

/*
 * @routine C7:5E95 SaveShowParty
 * WHAT IT DOES: Shows the characters who are in the party of the save slot on the screen.
 * HOW: Nothing for a slot whose two copies are both bad. A character is there when the first
 * byte of its record in the slot is 1.
 * WAITS: no.
 * Entry: Y, kept for the caller. Exit: Y of the last character shown, or as it came.
 */
u16 SaveShowParty(u16 y)
{
    u16 slot;

    if ((rd8(save_bad_copies_shifted) & 3) == 3) {
        return y;
    }
    slot = SaveFindShownSlot();
    if (rd8(save_memory + 643 + slot) == 1) {
        y = SaveShowFirst();
    }
    if (rd8(save_memory + 649 + slot) == 1) {
        y = SaveShowSecond();
    }
    if (rd8(save_memory + 655 + slot) == 1) {
        y = SaveShowThird();
    }
    return y;
}

/*
 * @routine C7:5EC8 MenuShowNamingFirst
 * WHAT IT DOES: Shows the first character on the screens for one character.
 * HOW: Figure 0.
 * WAITS: no.
 * Entry: nothing. Exit: the drawing routine's Y.
 */
u16 MenuShowNamingFirst(void)
{
    return MenuDrawFigure(NAMING_FIRST);
}

/*
 * @routine C7:5ECC MenuShowNamingSecond
 * WHAT IT DOES: Shows the second character on the screens for one character.
 * HOW: Figure 1.
 * WAITS: no.
 * Entry: nothing. Exit: the drawing routine's Y.
 */
u16 MenuShowNamingSecond(void)
{
    return MenuDrawFigure(NAMING_FIRST + 1);
}

/*
 * @routine C7:5ED0 MenuShowGridFirst
 * WHAT IT DOES: Shows the first character in the third set of places.
 * HOW: Figure 8.
 * WAITS: no.
 * Entry: nothing. Exit: the drawing routine's Y.
 */
u16 MenuShowGridFirst(void)
{
    return MenuDrawFigure(GRID_FIRST);
}

/*
 * @routine C7:5ED4 MenuShowGridSecond
 * WHAT IT DOES: Shows the second character in the third set of places.
 * HOW: Figure 9.
 * WAITS: no.
 * Entry: nothing. Exit: the drawing routine's Y.
 */
u16 MenuShowGridSecond(void)
{
    return MenuDrawFigure(GRID_FIRST + 1);
}

/*
 * @routine C7:5ED8 SaveShowFirst
 * WHAT IT DOES: Shows the first character on the screen about a save slot.
 * HOW: Figure 4.
 * WAITS: no.
 * Entry: nothing. Exit: the drawing routine's Y.
 */
u16 SaveShowFirst(void)
{
    return MenuDrawFigure(SAVE_FIRST);
}

/*
 * @routine C7:5EDC SaveShowSecond
 * WHAT IT DOES: Shows the second character on the screen about a save slot.
 * HOW: Figure 5.
 * WAITS: no.
 * Entry: nothing. Exit: the drawing routine's Y.
 */
u16 SaveShowSecond(void)
{
    return MenuDrawFigure(SAVE_FIRST + 1);
}

/*
 * @routine C7:5EDE MenuDrawFigure
 * WHAT IT DOES: Draws the first or the second character as a figure made of sprites.
 * HOW: Looks the figure up and draws its two blocks.
 * WAITS: no.
 * Entry: the figure's number. Exit: Y, the place after the last sprite.
 */
u16 MenuDrawFigure(u8 figure)
{
    struct r_x16_y16 at = MenuFindFigure(figure);

    return MenuDrawFigureBlocks(at.x, at.y).y;
}

/*
 * @routine C7:5EE3 MenuShowGridThird
 * WHAT IT DOES: Shows the third character in the third set of places.
 * HOW: Figure 10.
 * WAITS: no.
 * Entry: nothing. Exit: the drawing routine's Y.
 */
u16 MenuShowGridThird(void)
{
    return MenuDrawFigureThird(GRID_FIRST + 2);
}

/*
 * @routine C7:5EE7 MenuShowNamingThird
 * WHAT IT DOES: Shows the third character on the screens for one character.
 * HOW: Figure 2.
 * WAITS: no.
 * Entry: nothing. Exit: the drawing routine's Y.
 */
u16 MenuShowNamingThird(void)
{
    return MenuDrawFigureThird(NAMING_FIRST + 2);
}

/*
 * @routine C7:5EEB SaveShowThird
 * WHAT IT DOES: Shows the third character on the screen about a save slot.
 * HOW: Figure 6.
 * WAITS: no.
 * Entry: nothing. Exit: the drawing routine's Y.
 */
u16 SaveShowThird(void)
{
    return MenuDrawFigureThird(SAVE_FIRST + 2);
}

/*
 * @routine C7:5EED MenuDrawFigureThird
 * WHAT IT DOES: Draws the third character, who has twice as many sprites as the others.
 * HOW: Two figures one below the other, from a tile list of its own; the first starts at the
 * column the second goes back to. Four of the sprites are then moved off the screen, to line $F8.
 * WAITS: no.
 * Entry: the figure's number. Exit: Y, the place after the last sprite.
 */
u16 MenuDrawFigureThird(u8 figure)
{
    struct r_x16_y16 at = MenuFindFigure(figure);
    u8 column = rd8(menu_sprite_x);

    at = MenuDrawFigureBlocks(VER(0x5FC7, 0x6070), at.y);
    wr8(menu_sprite_x, column);
    inc8(menu_sprite_y);
    at = MenuDrawFigureBlocks(at.x, at.y);
    wr8(window_map + 105, HIDDEN_LINE);
    wr8(window_map + 109, HIDDEN_LINE);
    wr8(window_map + 137, HIDDEN_LINE);
    wr8(window_map + 141, HIDDEN_LINE);
    return at.y;
}

/*
 * @routine C7:5F13 MenuDrawFigureBlocks
 * WHAT IT DOES: Draws two blocks of four sprites side by side.
 * HOW: Each block leaves the place one column right and one line down of its start; the second
 * one starts a column further and a line back up.
 * WAITS: no.
 * Entry: X, the tile list; Y, the place in the sprite list. Exit: both, moved on.
 */
struct r_x16_y16 MenuDrawFigureBlocks(u16 tiles, u16 sprite)
{
    struct r_x16_y16 at = MenuDrawFigureBlock(tiles, sprite);

    inc8(menu_sprite_x);
    dec8(menu_sprite_y);
    return MenuDrawFigureBlock(at.x, at.y);
}

/*
 * @routine C7:5F20 MenuFindFigure
 * WHAT IT DOES: Finds where a figure stands and which tiles and sprites it takes.
 * HOW: Column and line come from a table by the figure's number; then the low two bits, the
 * character, give the tile list (16 bytes each) and the sprites (32 bytes each, from $10 on). A
 * last routine moves the figure on the screen that shows a grid.
 * WAITS: no.
 * Entry: the figure's number. Exit: X, the tile list; Y, the place in the sprite list.
 */
struct r_x16_y16 MenuFindFigure(u8 figure)
{
    struct r_x16_y16 at;
    u16 who = figure & 3;

    wr16(menu_sprite_x, rd16(menu_figure_place + (u16)(figure << 1)));
    at.x = (u16)(VER(0x5FA7, 0x6050) + who * 16);
    at.y = (u16)((who * 2 + 1) * 16);
    MenuMoveFigureToGrid();
    return at;
}
