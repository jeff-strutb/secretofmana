/* The pictures and colours of the big menus. */
#include "menu/menu_transfer.h"

#include <string.h>

#include "data/data.h"
#include "plus/plus.h"
#include "system/language.h"
#include "system/state.h"
#include "video/video.h"

enum { MENU_COLOURS = 32, SPRITE_COLOURS = 128 };

/* A palette of the menu has three colours in the data; its first is never seen. */
static void set_three(u16 *colours, int palette, int from)
{
    enum { PALETTE = 4, GIVEN = 3 };

    for (int i = 0; i < GIVEN; i++)
        colours[palette * PALETTE + 1 + i] = data.menu_colors[from * GIVEN + i];
}

/*
 * @routine C0:1F97 MenuSendBackground
 * @routine C0:205A MenuBackgroundBlock
 * WHAT IT DOES: Shows the pattern behind the windows: its tiles, its colours, and one block of four by four tiles again and
 * again.
 */
void MenuSendBackground(void)
{
    enum { TILES = 32, COLOURS = 16, FIRST_COLOUR = 32, BLOCK = 4, SIDE = 32 };
    const u16le *block = (const u16le *)data.background_block;
    u16 colours[COLOURS];

    video_tiles(TILES_MENU_BACK, 0, data.background_tiles, TILES);
    for (int i = 0; i < COLOURS; i++)
        colours[i] = data.background_colors[i];
    video_colours(FIRST_COLOUR, COLOURS, colours);
    for (int y = 0; y < SIDE; y++) {
        u16 row[SIDE];

        for (int x = 0; x < SIDE; x++)
            row[x] = block[y % BLOCK * BLOCK + x % BLOCK];
        video_map(MAP_MENU_BACK, 0, y, SIDE, 1, row);
    }
}

/*
 * @routine C0:20E5 MenuSendColors
 * @routine C0:20E4 MenuSendColorsFor
 * @routine C0:212F MenuColorsExchange
 * WHAT IT DOES: Sets the menu's first 32 colours: the background's own first one, then eight palettes of three. The American
 * version gives four of them others when the menu was opened as number 4 or 5; one of these stays, with the buttons' colours of the other
 * version.
 */
void MenuSendColors(int opened_for)
{
    enum { PALETTES = 8 };
    u16 colours[MENU_COLOURS] = { 0 };

    colours[0] = data.background_colors[0];
    for (int i = 0; i < PALETTES; i++)
        set_three(colours, i, i);
    if (!japanese && (opened_for == 4 || opened_for == 5)) {
        set_three(colours, 3, 2);
        set_three(colours, 5, 2);
        set_three(colours, 2, 6);
        if (!plus(PLUS_JAPANESE_BUTTON_COLORS))
            set_three(colours, 4, 6);
    }
    video_colours(0, MENU_COLOURS, colours);
}

/*
 * @routine C0:2010 MenuSendCursorTiles
 * WHAT IT DOES: Shows two small tiles for sprites, and three colours for them.
 * HOW: The data has half of each tile's planes; the others are empty.
 */
void MenuSendCursorTiles(void)
{
    enum { FIRST_TILE = 32, TILES = 2, ROWS = 8, PALETTE = 8, COLOURS = 3 };
    u16 colours[COLOURS];

    for (int i = 0; i < TILES; i++) {
        u16le tile[2 * ROWS];

        memset(tile, 0, sizeof tile);
        memcpy(tile, &data.small_cursor_tiles[i * ROWS], ROWS * sizeof tile[0]);
        video_tiles(TILES_MENU_SPRITES, FIRST_TILE + i, tile, 1);
    }
    for (int i = 0; i < COLOURS; i++)
        colours[i] = data.menu_colors[PALETTE * COLOURS + i];
    video_colours(SPRITE_COLOURS + 1, COLOURS, colours);
}

/*
 * @routine C0:1F5B MenuSendSprites
 * WHAT IT DOES: Shows the menu's sprites.
 */
void MenuSendSprites(void) { video_sprites(g.menu_sprites); }

/*
 * @routine C0:25AD MenuSendTileMap
 * WHAT IT DOES: Shows the whole map of windows and text.
 */
void MenuSendTileMap(void)
{
    enum { SIDE = 32 };

    video_map(MAP_MENU, 0, 0, SIDE, SIDE, g.menu_tilemap);
}
