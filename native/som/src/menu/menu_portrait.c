/* menu_portrait.c: the heroes shown as sprites on the menu screens, and their graphics. */
#include "menu/menu_sprites.h"

#include "data/data.h"
#include "menu/menu_screens.h"
#include "plus/fashion.h"
#include "plus/plus.h"
#include "save/save.h"
#include "system/state.h"
#include "video/video.h"
#include "system/language.h"

enum { TILE_DOTS = 8, OUT_OF_SIGHT = 0xF8 };
enum { BLOCK_SPRITES = 4, FIGURE_SPRITES = 2 * BLOCK_SPRITES };

/* where a figure stands, in tiles */
typedef struct FigurePosition { int column, line; } FigurePosition;

/*
 * @routine C7:6CEB MenuMoveFigureToGrid
 * WHAT IT DOES: On the action grid, the place of the character's figure on the chosen square.
 * HOW: Four tiles a square, plus a margin. The third character stands one tile further left and down.
 */
static FigurePosition place_on_grid(void)
{
    const int MARGIN_LEFT = japanese ? 5 : 6, MARGIN_TOP = 6;
    FigurePosition at = { g.action_grid_square % 4 * 4 + MARGIN_LEFT, g.action_grid_square / 4 * 4 + MARGIN_TOP };

    if (g.menu_member == 2) {
        at.column--;
        at.line++;
    }
    return at;
}

/*
 * @routine C7:5F20 MenuFindFigure
 * WHAT IT DOES: Finds where a figure stands.
 */
static FigurePosition find_place(FigurePlace place, int hero)
{
    const u8 *at = &data.menu_figure_place[(place + hero) * 2];

    if (g.menu_screen == MENU_SCREEN_ACTION_GRID)
        return place_on_grid();
    return (FigurePosition){ at[1], at[0] };
}

/*
 * @routine C7:5F13 MenuDrawFigureBlocks
 * @routine C7:6D17 MenuDrawFigureBlock
 * @routine C7:6D30 MenuPutFigureSprite
 * WHAT IT DOES: Makes the eight sprites of a figure, two across and four down.
 */
static void draw_figure(Sprite *sprites, const u16le *looks, FigurePosition at)
{
    for (int i = 0; i < FIGURE_SPRITES; i++) {
        sprites[i].x = (u8)((at.column + i % 2) * TILE_DOTS);
        sprites[i].y = (u8)((at.line + i / 2) * TILE_DOTS);
        sprites[i].look = looks[i];
    }
}

/*
 * @routine C7:5EDE MenuDrawFigure
 * @routine C7:5EED MenuDrawFigureThird
 * @routine C7:5EC8 MenuShowNamingFirst
 * @routine C7:5ECC MenuShowNamingSecond
 * @routine C7:5EE7 MenuShowNamingThird
 * @routine C7:5ED0 MenuShowGridFirst
 * @routine C7:5ED4 MenuShowGridSecond
 * @routine C7:5EE3 MenuShowGridThird
 * @routine C7:5ED8 SaveShowFirst
 * @routine C7:5EDC SaveShowSecond
 * @routine C7:5EEB SaveShowThird
 * WHAT IT DOES: Draws a character as a figure made of sprites.
 * HOW: Each has sprites of his own in the list, from the fourth on. The third has twice as many as the others: two figures
 * side by side, of which four sprites are then moved out of the picture.
 */
void MenuDrawFigure(FigurePlace place, int hero)
{
    enum { FIRST_SPRITE = 4, THIRD_HERO = 2 };
    static const u8 unused[] = { 6, 7, 14, 15 };
    Sprite *sprites = &g.menu_sprites[FIRST_SPRITE + hero * FIGURE_SPRITES];
    const u16le *looks = &data.menu_figure_tiles[hero * FIGURE_SPRITES];
    FigurePosition at = find_place(place, hero);

    draw_figure(sprites, looks, at);
    if (hero != THIRD_HERO)
        return;
    at.column += 2;
    draw_figure(sprites + FIGURE_SPRITES, looks + FIGURE_SPRITES, at);
    for (int i = 0; i < COUNT(unused); i++)
        sprites[unused[i]].y = OUT_OF_SIGHT;
}

/*
 * @routine C7:5217 MenuShowMember
 * WHAT IT DOES: Shows the character the screen is about.
 */
void MenuShowMember(void)
{
    MenuDrawFigure(FIGURE_NAMING, g.menu_member);
}

/*
 * @routine C7:5E95 SaveShowParty
 * WHAT IT DOES: Shows the characters who are in the party of a save slot; none for a slot without a good copy.
 */
void SaveShowParty(int slot)
{
    if (!save_slot_good(slot))
        return;
    for (int hero = 0; hero < HEROES; hero++) {
        if (save_hero_there(slot, hero))
            MenuDrawFigure(FIGURE_SAVE, hero);
    }
}

/* the sprites' colours, from the palette's second one on: the first is never seen */
static void send_palette(int hero, const u16 colours[HERO_COLOURS])
{
    enum { SPRITE_COLOURS = 128, FIRST_PALETTE = 1 };

    video_colours(SPRITE_COLOURS + (FIRST_PALETTE + hero) * 16 + 1, HERO_COLOURS, colours);
}

static void send_plain_colours(int hero)
{
    enum { SETS_OF_HEROES = 128 };
    const u16le *from = &data.object_colour_sets[(SETS_OF_HEROES + hero) * HERO_COLOURS];
    u16 colours[HERO_COLOURS];

    for (int i = 0; i < COUNT(colours); i++)
        colours[i] = from[i];
    send_palette(hero, colours);
}

/* "New Game +": the hero is seen in his armour. */
static void send_dressed(int hero, const u8 armour[3])
{
    u16 colours[HERO_COLOURS];

    plus_dress(colours, hero, armour);
    send_palette(hero, colours);
}

static void send_seed_colours(void)
{
    enum { FIRST = 0xC0 };
    u16 colours[64];

    for (int i = 0; i < COUNT(colours); i++)
        colours[i] = data.status_sprite_colours[i];
    video_colours(FIRST, COUNT(colours), colours);
}

/*
 * @routine C7:5DF9 MenuLoadSpriteGraphics
 * WHAT IT DOES: Sends the figures' tiles and colours, and on the status screen those of the Mana Seeds.
 */
void MenuLoadSpriteGraphics(void)
{
    enum { FIRST_TILE = 48, HERO_TILES = 8, SEED_TILES = 16 };

    video_tiles(TILES_MENU_SPRITES, FIRST_TILE, data.menu_hero_1_tiles, HERO_TILES);
    video_tiles(TILES_MENU_SPRITES, FIRST_TILE + HERO_TILES, data.menu_hero_2_tiles, HERO_TILES);
    video_tiles(TILES_MENU_SPRITES, FIRST_TILE + 2 * HERO_TILES, data.menu_hero_3_tiles, HERO_TILES);
    if (g.menu_screen == MENU_SCREEN_STATUS) {
        video_tiles(TILES_MENU_SPRITES, FIRST_TILE + 3 * HERO_TILES, data.status_sprite_tiles, SEED_TILES);
        send_seed_colours();
    }
    for (int hero = 0; hero < HEROES; hero++) {
        if (plus(PLUS_FUNCTIONAL_FASHION))
            send_dressed(hero, g.actors[hero].armour);
        else
            send_plain_colours(hero);
    }
}

void MenuColoursOfSaved(int slot)
{
    for (int hero = 0; hero < HEROES; hero++) {
        if (save_slot(slot)->plus && data_art(&(u32){ 0 }) != NULL)
            send_dressed(hero, save_armour(slot, hero));
        else
            send_plain_colours(hero);
    }
}
