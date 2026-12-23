/* action_grid.c: how an ally fights by himself: a square on a grid of 4 by 4, and the charge to go for. */
#include "menu/action_grid.h"

#include "data/data.h"
#include "menu/menu_setup.h"
#include "menu/menu_sprites.h"
#include "menu/menu_text.h"
#include "menu/menu_transfer.h"
#include "menu/name_entry.h"
#include "menu/skill_screens.h"
#include "plus/plus.h"
#include "sprite/script_run.h"
#include "system/state.h"
#include "system/language.h"

enum { MAP_COLUMNS = 32, TILES_A_LETTER = 4 };

/* One letter of the text in the map: two tiles, one over the other. */
static void put_letter(int cell, int tile)
{
    g.menu_tilemap[cell] = (u16)tile;
    g.menu_tilemap[cell + MAP_COLUMNS] = (u16)(tile + 2);
}

/*
 * @routine C7:6C58 MenuDrawChargeLevels
 * WHAT IT DOES: Draws the numbers of the charges, from 0 to the skill level with the weapon.
 */
static void MenuDrawChargeLevels(int level)
{
    const int FIRST_CELL = japanese ? 218 : 221, FIRST_TILE = japanese ? 0x2100 : 0x2180;

    g.menu_choice_count = (u8)(level + 1);
    for (int i = 0; i < g.menu_choice_count; i++)
        put_letter(FIRST_CELL + i * 2 * MAP_COLUMNS, FIRST_TILE + i * TILES_A_LETTER);
}

/*
 * @routine C7:6BE3 MenuSetupActionGrid
 * @routine C7:6C92 MenuFindMemberWeapon
 * WHAT IT DOES: Sets up the action grid for the character chosen.
 * HOW: The cursor starts on the character's stored square. A stored charge over the skill level with the weapon in hand is
 * lowered to it.
 */
void MenuSetupActionGrid(void)
{
    enum { HELP_ACTION_GRID = 4 };
    int member = g.menu_character;
    int level = MenuGetWeaponLevel(g.actors[member].weapon_type);
    int charge = g.hero_charge_wanted[member];

    g.help_text = HELP_ACTION_GRID;
    g.menu_member = (u8)member;
    g.action_grid_square = g.member_grid_square[member];
    MenuDrawScreen();
    MenuDrawChargeLevels(level);
    MenuSendTileMap();
    MenuSpritesHideAll();
    MenuLoadSpriteGraphics();
    g.menu_choice = (u8)(charge > level ? level : charge);
    MenuPlaceChargeCursor();
    MenuShowMember();
    MenuSendSprites();
    MenuFinishOpen();
    MenuCursorRestart();
    g.menu_charge_chosen = false;
}

/*
 * @routine C7:6C45 MenuPlaceChargeCursor
 * WHAT IT DOES: Puts the frame round the charge chosen.
 */
void MenuPlaceChargeCursor(void)
{
    const int COLUMN = japanese ? 0xC8 : 0xE3, FIRST_LINE = 0x30, LINES_APART = 16;

    NameEntryPlaceFrame(COLUMN, FIRST_LINE + g.menu_choice * LINES_APART);
}

/*
 * @routine C7:6CA7 MenuStoreActionGrid
 * WHAT IT DOES: Stores the square and the charge with the character and has the character fight that way.
 */
void MenuStoreActionGrid(void)
{
    enum { KEPT = 0x80, FIRST_HERO_KIND = 0x80 };
    int member = g.menu_member;
    int square = g.action_grid_square;

    g.member_grid_square[member] = (u8)square;
    g.member_fighting_ways[member] = (g.member_fighting_ways[member] & KEPT) | data.action_grid_ways[square];
    g.action_grid_chosen[member] = data.action_grid_numbers[square];
    g.hero_charge_wanted[member] = g.menu_choice;
    if (plus(PLUS_SPELLS_CANCEL_CHARGING)) {
        g.actors[member].charge_step = 0;
        g.actors[member].charge_level = 0;
    }
    ActorScriptStart(&g.actors[member], (u8)(FIRST_HERO_KIND + member));
}

/*
 * @routine C7:6D5F MenuShowHelpLine
 * WHAT IT DOES: Lays one line of help text into the tile map and asks for the map to be sent.
 * HOW: An empty cell behind the last letter hides the end of a longer line.
 */
static void MenuShowHelpLine(int first_tile, int letters)
{
    const int FIRST_CELL = japanese ? 45 : 33;
    int cell = FIRST_CELL;

    for (int i = 0; i < letters; i++, cell++)
        put_letter(cell, first_tile + i * TILES_A_LETTER);
    g.menu_tilemap[cell] = 0;
    g.menu_tilemap[cell + MAP_COLUMNS] = 0;
    g.menu_map_changed = true;
}

/*
 * @routine C7:6D57 MenuShowGridHelp
 * WHAT IT DOES: Shows the line of help for choosing a square on the grid.
 */
void MenuShowGridHelp(void)
{
    MenuShowHelpLine(japanese ? 0x2088 : 0x2090, japanese ? 15 : 29);
}

/*
 * @routine C7:6D5C MenuShowChargeHelp
 * WHAT IT DOES: Shows the line of help for choosing the charge.
 */
void MenuShowChargeHelp(void)
{
    MenuShowHelpLine(japanese ? 0x20C8 : 0x2108, japanese ? 14 : 29);
}
