/* status_screen.c: the status screen: its set-up, its tile map, the Mana Seeds, and the numbers with their gauges. */
#include "menu/status_screen.h"

#include "menu/menu_setup.h"
#include "menu/menu_sprites.h"
#include "menu/menu_text.h"
#include "menu/menu_transfer.h"
#include "system/state.h"
#include "video/video.h"
#include "system/language.h"

enum { MAP_COLUMNS = 32, NUMBERS = 10 };

/* What the numbers stand for, in the order of the screen. */
enum { STRENGTH, AGILITY, CONSTITUTION, INTELLIGENCE, WISDOM, ATTACK, HIT_PERCENT, DEFENCE, EVADE_PERCENT, MAGIC_DEFENCE };

/*
 * @routine C7:6BB7 MenuIsMemberThere
 * WHAT IT DOES: Tells whether a character is in the party.
 */
bool MenuIsMemberThere(int hero)
{
    return g.actors[hero].state == 1;
}

/* ---- the Mana Seeds ---- */

/*
 * @routine C7:63C5 StatusPutSeedSprites
 * WHAT IT DOES: Makes the four sprites of one Mana Seed, a square of 16 by 16 dots.
 */
static void StatusPutSeedSprites(Sprite sprites[4], int look, int x, int y)
{
    for (int i = 0; i < 4; i++) {
        sprites[i].x = (s16)(x + i % 2 * 8);
        sprites[i].y = (s16)(y + i / 2 * 8);
        sprites[i].look = (u16)(look + i);
    }
}

/*
 * @routine C7:6367 StatusShowSeeds
 * @routine C7:63AD StatusPutSeed
 * WHAT IT DOES: Shows the Mana Seeds as sprites, twelve dots apart.
 * HOW: Only for a character without ailments, whose names would be in the way. State 1 and state 2 of a seed have different
 * tiles; any other shows nothing. Two seeds share a palette. The list is filled from its middle towards its front.
 */
static void StatusShowSeeds(void)
{
    enum { SEEDS = 8, LINE = 0x90, FIRST_COLUMN = 0x10, COLUMNS_APART = 12, BEHIND_FIRST = 68 };
    enum { LIT = 1, DARK = 2, FIRST_LOOK = 0x1848, LIT_TILES = 0, DARK_TILES = 8, SECOND_TILES = 4 };
    Sprite *sprites = &g.menu_sprites[BEHIND_FIRST];

    if (StatusGetAilments() != 0)
        return;
    for (int seed = 0; seed < SEEDS; seed++) {
        int state = g.event_flags[FLAG_MANA_SEEDS + seed];
        int palette = seed / 2;
        int tiles = (state == LIT ? LIT_TILES : DARK_TILES) + (seed % 2 != 0 ? SECOND_TILES : 0);

        if (state != LIT && state != DARK)
            continue;
        sprites -= 4;
        StatusPutSeedSprites(sprites, FIRST_LOOK + (palette << 9) + tiles, FIRST_COLUMN + seed * COLUMNS_APART, LINE);
    }
}

/* ---- the gauges ---- */

/*
 * @routine C7:6B55 StatusMakeGaugeTiles
 * @routine C7:6B96 StatusFillHalfTile
 * WHAT IT DOES: Makes the 16 tiles of a gauge, from one dot filled to all, and sends them.
 * HOW: A pattern of 16 dots gets one dot more from the left each time. Each is a pair of tiles, for the picture of 512 dots
 * across; four rows of a tile are filled, in both planes, and four are empty.
 */
static void StatusMakeGaugeTiles(void)
{
    enum { WIDTHS = 16, FIRST_TILE = 48, HALF_TILE = 8, TILE_BYTES = 16 };
    u8 tiles[WIDTHS * 2][TILE_BYTES] = { 0 };

    for (int i = 0; i < WIDTHS; i++) {
        u16 dots = (u16)(0xFFFF << (WIDTHS - 1 - i));

        for (int byte = 0; byte < HALF_TILE; byte++) {
            tiles[i * 2][byte] = (u8)(dots >> 8);
            tiles[i * 2 + 1][byte] = (u8)dots;
        }
    }
    video_tiles(TILES_MENU, FIRST_TILE, tiles, WIDTHS * 2);
}

/*
 * @routine C7:684D StatusScaleNumber
 * WHAT IT DOES: Turns a number into the length of its gauge in dots.
 * HOW: Most count a dot for each point, the attack ten sixteenths. The two defences are made an eighth as long, less one
 * point first: the 16 bits run over with 0 points, and the gauge is as long as can be.
 */
static int StatusScaleNumber(int which, u16 number)
{
    if (which == ATTACK)
        return number * 10 / 16;
    if (which == DEFENCE || which == MAGIC_DEFENCE)
        return (u16)(number - 1) >> 3;
    return number;
}

/*
 * @routine C7:67E6 StatusDrawGauge
 * @routine C7:67D8 StatusDrawGaugeOfNumber
 * @routine C7:681F StatusSendGaugeTiles
 * WHAT IT DOES: Draws one gauge straight into the map on the screen, over what lies there.
 * HOW: So many full tiles, and one more for the rest. One that is too long for its row goes on in the next, up to the end of
 * the map; the original wrote on behind it, where the menu has nothing to show.
 */
static void StatusDrawGauge(int row, int length)
{
    enum { FIRST_CELL = 152, DOTS_A_TILE = 16, FULL_TILE = 0x204E, PART_TILES = 0x2030, FIRST_PALETTE = 3 };
    int palette = (FIRST_PALETTE + g.menu_character) << 10;
    int cell = FIRST_CELL + row * 2 * MAP_COLUMNS;

    for (; length > 0 && cell < COUNT(g.menu_tilemap); length -= DOTS_A_TILE, cell++) {
        u16 tile = (u16)(palette + (length >= DOTS_A_TILE ? FULL_TILE : PART_TILES + length * 2));

        video_map(MAP_MENU, cell % MAP_COLUMNS, cell / MAP_COLUMNS, 1, 1, &tile);
    }
}

/* ---- the numbers ---- */

/*
 * @routine C7:67A6 StatusSwapNumbers
 * @routine C7:67BF StatusTakeByteNumber
 * @routine C7:67CC StatusTakeWordNumber
 * @routine C7:67CF StatusTakeByte
 * WHAT IT DOES: Takes the ten numbers out of the character's record.
 */
static void take_numbers(const Actor *hero, u16 numbers[NUMBERS])
{
    numbers[STRENGTH] = hero->strength;
    numbers[AGILITY] = hero->agility;
    numbers[CONSTITUTION] = hero->constitution;
    numbers[INTELLIGENCE] = hero->intelligence;
    numbers[WISDOM] = hero->wisdom;
    numbers[ATTACK] = hero->attack;
    numbers[HIT_PERCENT] = hero->hit_percent;
    numbers[DEFENCE] = hero->defence;
    numbers[EVADE_PERCENT] = hero->evade_percent;
    numbers[MAGIC_DEFENCE] = hero->magic_defence;
}

/* The ends of labels that are too long for their place: ON of CONSTITUTION and CE of INTELLIGENCE over the two blanks before
   a number of two digits; in the Japanese version one letter over its one blank, which is five codes back, since each digit has
   its page before it. As in the original, the Japanese letter takes the place of other codes when the constitution has not two
   digits: with one the last digit of the number before, with three the first digit. */
static void put_label_end(MenuText *text, int which)
{
    enum { LETTER_O = 0xA9, LETTER_N = 0xA8, LETTER_C = 0x9D, LETTER_E = 0x9F, LETTER_JP = 0x91 };
    u8 *end = &text->codes[text->length];

    if (japanese) {
        if (which == CONSTITUTION)
            end[-5] = LETTER_JP;
    } else if (which == CONSTITUTION) {
        end[-4] = LETTER_O;
        end[-3] = LETTER_N;
    } else if (which == INTELLIGENCE) {
        end[-4] = LETTER_C;
        end[-3] = LETTER_E;
    }
}

/*
 * @routine C7:66E1 StatusDrawNumbers
 * WHAT IT DOES: Draws the character's numbers, with a gauge for each.
 * HOW: Two lines of five; the map shows each line as five rows. The original makes a third line of numbers it has not set,
 * whose tiles are in no map or are made anew by StatusDrawLines.
 */
static void StatusDrawNumbers(void)
{
    const int NUMBERS_A_LINE = 5, FIRST_TILE = japanese ? 240 : 280, TILES_A_LINE = japanese ? 60 : 40;
    u16 numbers[NUMBERS];
    MenuText text = { 0 };

    take_numbers(&g.actors[g.menu_character], numbers);
    for (int which = 0; which < NUMBERS; which++) {
        StatusDrawGauge(which, StatusScaleNumber(which, numbers[which]));
        if (!japanese)
            TextPutBlank(&text);
        TextPutThreeDigits(&text, numbers[which]);
        put_label_end(&text, which);
        if (which % NUMBERS_A_LINE == NUMBERS_A_LINE - 1)
            TextPutLineEnd(&text);
    }
    TextDrawLines(&text, NUMBERS / NUMBERS_A_LINE, FIRST_TILE, TILES_A_LINE, TILES_A_LINE);
}

/* ---- the map ---- */

/*
 * @routine C7:6B31 StatusLayRows
 * @routine C7:6B23 StatusLayFourRows
 * @routine C7:6B2B StatusLayTenRows
 * WHAT IT DOES: Lays rows of letters into the tile map, tile numbers running on, and returns the next one.
 * HOW: A letter is two cells, one over the other.
 */
static int StatusLayRows(int tile, int cell, int width, int rows)
{
    for (int row = 0; row < rows; row++) {
        for (int i = 0; i < width; i++) {
            u16 *letter = &g.menu_tilemap[cell + row * 2 * MAP_COLUMNS + i];

            letter[0] = (u16)tile;
            letter[MAP_COLUMNS] = (u16)(tile + 2);
            tile += 4;
        }
    }
    return tile;
}

/*
 * @routine C7:6ADF StatusLayText
 * WHAT IT DOES: Lays the tiles of the status screen's text into the tile map and sends the map.
 * HOW: Two blocks of ten rows of letters, the labels and the numbers, whose tile numbers run on. With ailments a third
 * block of four rows takes on from the tile that is in the map already, in other colours, and a frame tile goes to both
 * ends of two rows, mirrored at the right.
 */
static void StatusLayText(void)
{
    const int FIRST_TILE = 0x2050, LABELS_AT = 113, LABEL_LETTERS = japanese ? 4 : 5;
    const int NUMBERS_AT = japanese ? 117 : 118, NUMBER_LETTERS = japanese ? 3 : 2, NUMBER_ROWS = 10;
    enum { AILMENTS_AT = 513, AILMENT_LETTERS = 14, AILMENT_ROWS = 4, AILMENT_COLOURS = 0x1400 };
    enum { EDGE = 0x2022, MIRRORED = 0x4000, EDGE_AT = 640, WIDTH = 15 };
    int tile = StatusLayRows(FIRST_TILE, LABELS_AT, LABEL_LETTERS, NUMBER_ROWS);

    StatusLayRows(tile, NUMBERS_AT, NUMBER_LETTERS, NUMBER_ROWS);
    if (StatusGetAilments() != 0) {
        StatusLayRows(g.menu_tilemap[AILMENTS_AT] | AILMENT_COLOURS, AILMENTS_AT, AILMENT_LETTERS, AILMENT_ROWS);
        for (int row = 0; row < 2; row++) {
            u16 *edge = &g.menu_tilemap[EDGE_AT + row * MAP_COLUMNS];

            edge[0] = EDGE;
            edge[WIDTH] = EDGE | MIRRORED;
        }
    }
    MenuSendTileMap();
}

/*
 * @routine C7:633C MenuSetupStatus
 * @routine C7:6AD2 StatusShowFigure
 * WHAT IT DOES: Sets up the status screen.
 */
void MenuSetupStatus(void)
{
    enum { HELP_STATUS = 8 };

    g.help_text = HELP_STATUS;
    StatusMakeGaugeTiles();
    MenuDrawScreen();
    MenuLoadSpriteGraphics();
    StatusLayText();
    StatusDrawNumbers();
    StatusDrawLines();
    MenuSpritesHideAll();
    MenuDrawFigure(FIGURE_STATUS, g.menu_character);
    StatusShowSeeds();
    MenuSendSprites();
    MenuFinishOpen();
}
