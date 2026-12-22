/* The action grid: how an ally fights, a place on a grid of 4 by 4, and the charge level to go for. */
#include "som.h"

enum {
    HELP_ACTION_GRID = 4, ACTION_GRID = 4,      /* text and screen */
    CHARGE_CHOICE = 0x20,                       /* $A212 */
    SEND_MAP = 0x02,                            /* $A20A */
    NEXT_ROW = 0x40, TWO_ROWS = 0x80,
    CURSOR_BLINK = 10
};

/*
 * @routine C7:6BE3 MenuSetupActionGrid
 * WHAT IT DOES: Sets up the action grid for the character chosen.
 * HOW: The cursor starts on the character's stored square. Draws the charge gauge with as many steps as the
 * weapon's skill level allows, and lowers a stored charge that is over that level. The weapon's level is
 * read once more from where the gauge's routine left it.
 * WAITS: in the sending of the tiles.
 * Entry: nothing. Exit: Y as the figure's drawing leaves it.
 */
u16 MenuSetupActionGrid(void)
{
    wr8(help_text, HELP_ACTION_GRID);
    u16 member = rd8(menu_character);
    wr8(menu_member, (u8)member);
    wr8(number_digits, rd8(member_grid_square + member));
    MenuDrawScreenFar();
    MenuDrawChargeLevels();
    MenuSendTileMapFar();
    (void)MenuSpritesHideAllFar();
    MenuLoadSpriteGraphics();
    wr8(menu_count_rows, rd8(menu_sprite_y));
    member = rd8(menu_member);
    u8 charge = rd8(hero_charge_wanted + member);
    if (charge >= rd8(menu_count_rows)) {
        charge = rd8(menu_count_rows);
    }
    wr8(menu_choice, charge);
    MenuPlaceChargeCursor();
    (void)NameEntryPlaceFrame();
    u16 left = MenuShowMember();
    MenuSendSpritesFar();
    MenuFinishOpenFar();
    wr8(cursor_blink_wait, CURSOR_BLINK);
    clear8(menu_state, CHARGE_CHOICE);
    return left;
}

/*
 * @routine C7:6C45 MenuPlaceChargeCursor
 * WHAT IT DOES: Works out where the cursor stands on the charge gauge.
 * HOW: 16 lines a level from line $30 on, always the same column.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPlaceChargeCursor(void)
{
    wr8(menu_sprite_y, (u8)((rd8(menu_choice) << 4) + 0x30));
    wr8(menu_sprite_x, VER(0xE3, 0xC8));
}

/*
 * @routine C7:6C58 MenuDrawChargeLevels
 * WHAT IT DOES: Draws the numbers of the charge levels, as many as the weapon's skill level allows.
 * HOW: Has the level written as text to learn its digit, and takes the count from that, one more than the
 * level. Each number is a cell over another, two rows apart from the next.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the count is at $7E:A200 and the level at $A15A.
 */
void MenuDrawChargeLevels(void)
{
    enum { DIGIT_ZERO = VER(0x00B5, 0x0080) };
    enum { FIRST_CELL = VER(0x01BA, 0x01B4), FIRST_TILE = VER(0x2180, 0x2100) };

    MenuFindMemberWeapon();
    (void)MenuPutWeaponLevel(0);
#if JP
    u16 digit = rd16(window_map + 1);                 /* after its page byte */
#else
    u16 digit = rd16(window_map);
#endif
    u16 count = (u16)(digit - DIGIT_ZERO + 1) & 0x00FF;
    wr16(menu_choice_count, count);
    wr16(menu_count_rows, count);
    u16 cell = FIRST_CELL;
    u16 tile = FIRST_TILE;
    do {
        wr16(menu_tilemap + cell, tile);
        tile += 2;
        wr16(menu_tilemap + 64 + cell, tile);
        cell += TWO_ROWS;
        tile += 2;
    } while (dec16(menu_count_rows) != 0);
}

/*
 * @routine C7:6C92 MenuFindMemberWeapon
 * WHAT IT DOES: Fetches which kind of weapon the character holds.
 * HOW: A byte of the character's record.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the kind is at $7E:A175.
 */
void MenuFindMemberWeapon(void)
{
    u16 record = (u16)(rd8(menu_character) << 9);

    wr8(menu_count_rows, rd8(actor_weapon_type + record));
}

/*
 * @routine C7:6CA7 MenuStoreActionGrid
 * WHAT IT DOES: Stores the square and the charge with the character and has the character fight that way.
 * HOW: Two tables turn the square into two numbers: one goes into the low bits of the character's byte at
 * $7E:CC73, whose top bit is kept, the other to $CC7A. Then the actor's script is started anew.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the script's start leaves it.
 */
u16 MenuStoreActionGrid(void)
{
    u16 member = rd8(menu_member);
    u8 square = rd8(number_digits);

    wr8(member_grid_square + member, square);
    wr8(menu_scratch, rd8(action_grid_ways + square));
    u8 way = rd8(member_fighting_ways + member) & 0x80;
    way |= rd8(menu_scratch);
    wr8(member_fighting_ways + member, way);
    wr8(action_grid_chosen + member, rd8(action_grid_numbers + square));
    wr8(hero_charge_wanted + member, rd8(menu_choice));
    return ActorDoorScriptStart((u8)(member + 0x80), (u16)((member << 9) + PTR(member_in_use))).y;
}

/*
 * @routine C7:6CEB MenuMoveFigureToGrid
 * WHAT IT DOES: On the action grid, puts the character's figure on the chosen square.
 * HOW: The square's column and row times four, plus a margin. The third character stands one unit further
 * left and down. On other screens nothing happens.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuMoveFigureToGrid(void)
{
    if (rd8(menu_screen) != ACTION_GRID) {
        return;
    }
    u8 square = rd8(number_digits);
    wr8(menu_sprite_y, (u8)((square & 0x03) * 4 + VER(6, 5)));
    wr8(menu_sprite_x, (u8)((square & 0xFC) + 6));
    if (rd8(menu_member) == 2) {
        dec8(menu_sprite_y);
        inc8(menu_sprite_x);
    }
}

/*
 * @routine C7:6D17 MenuDrawFigureBlock
 * WHAT IT DOES: Makes the four sprites of one block of a figure, two by two.
 * HOW: Upper left, upper right, lower left, lower right. The place is left at the last of them.
 * WAITS: no.
 * Entry: X, the tile list; Y, the place in the sprite list. Exit: both, moved on.
 */
struct r_x16_y16 MenuDrawFigureBlock(u16 tiles, u16 sprite)
{
    struct r_x16_y16 at = MenuPutFigureSprite(tiles, sprite);

    inc8(menu_sprite_y);
    at = MenuPutFigureSprite(at.x, at.y);
    dec8(menu_sprite_y);
    inc8(menu_sprite_x);
    at = MenuPutFigureSprite(at.x, at.y);
    inc8(menu_sprite_y);
    return MenuPutFigureSprite(at.x, at.y);
}

/*
 * @routine C7:6D30 MenuPutFigureSprite
 * WHAT IT DOES: Makes one sprite of a figure.
 * HOW: Column and row times eight, then tile and attributes from the list in bank C7.
 * WAITS: no.
 * Entry: X, the tile list; Y, the place in the sprite list. Exit: both, moved on.
 */
struct r_x16_y16 MenuPutFigureSprite(u16 tiles, u16 sprite)
{
    wr8(window_map + sprite, (u8)(rd8(menu_sprite_y) << 3));
    sprite++;
    wr8(window_map + sprite, (u8)(rd8(menu_sprite_x) << 3));
    sprite++;
    for (int n = 0; n < 2; n++) {
        wr8(window_map + sprite, rd8(window_data_bank + tiles));
        sprite++;
        tiles++;
    }
    return (struct r_x16_y16){ tiles, sprite };
}

/*
 * @routine C7:6D57 MenuShowGridHelp
 * WHAT IT DOES: Shows the line of help for choosing a square on the grid.
 * HOW: Names the line's first tile to the shared routine; the Japanese version also its length.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShowGridHelp(void)
{
#if JP
    wr16(menu_count_inner, 0x000F);
#endif
    MenuShowHelpLine(VER(0x2090, 0x2088));
}

/*
 * @routine C7:6D5C MenuShowChargeHelp
 * WHAT IT DOES: Shows the line of help for choosing the charge level.
 * HOW: Names the line's first tile to the shared routine; the Japanese version also its length.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShowChargeHelp(void)
{
#if JP
    wr16(menu_count_inner, 0x000E);
#endif
    MenuShowHelpLine(VER(0x2108, 0x20C8));
}

/*
 * @routine C7:6D5F MenuShowHelpLine
 * WHAT IT DOES: Lays one line of help text into the tile map and asks for the map to be sent.
 * HOW: Two cells a letter, one over the other; the American line always has 29. An empty cell after the
 * last one hides the end of a longer line.
 * WAITS: no.
 * Entry: the line's first tile. Exit: nothing.
 */
void MenuShowHelpLine(u16 tile)
{
    u16 cell = VER(0x0042, 0x005A);

#if !JP
    wr16(menu_count_inner, 0x001D);
#endif
    do {
        wr16(menu_tilemap + cell, tile);
        tile += 2;
        wr16(menu_tilemap + 64 + cell, tile);
        cell += 2;
        tile += 2;
    } while (dec16(menu_count_inner) != 0);
    wr16(menu_tilemap + cell, 0);
    wr16(menu_tilemap + 64 + cell, 0);
    set8(menu_flags, SEND_MAP);
}
