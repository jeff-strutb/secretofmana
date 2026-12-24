/* menu_text.c: a menu screen's texts: the letters of its lines as tiles, and the labels on the map. */
#include "menu/menu_text.h"

#include <string.h>

#include "input/told.h"
#include "menu/menu_screens.h"
#include "menu/menu_setup.h"
#include "menu/menu_transfer.h"
#include "menu/save_screen.h"
#include "menu/start_screen.h"
#include "menu/text_inside.h"
#include "menu/touch_help.h"
#include "menu/window_edit.h"
#include "video/video.h"
#include "system/language.h"

enum { IN_FRONT = 0x2000 };                     /* of a tile word */
enum { ROW = 32 };                              /* cells of g.menu_tilemap */
#define TILES_A_LETTER (japanese ? 4 : 2)
enum { LINE_TILES = 64 };                       /* in both: 16 letters of four tiles, or 32 of two */
enum { FIRST_LABEL_TILE = 0x50 };

/* Four dots, each of them twice. */
static u8 widened(int dots)
{
    int wide = 0;

    for (int bit = 0; bit < 4; bit++) {
        if (dots & 1 << bit)
            wide |= 3 << bit * 2;
    }
    return (u8)wide;
}

/*
 * @routine C0:2169 TextWidenFrameTiles
 * @routine C0:2191 TextWidenByte
 */
void TextWidenFrameTiles(const u8 *tiles, int count, u8 *wide)
{
    enum { TILE_BYTES = 16 };

    for (int tile = 0; tile < count; tile++) {
        for (int i = 0; i < TILE_BYTES; i++, tiles++, wide++) {
            wide[0] = widened(*tiles >> 4);
            wide[TILE_BYTES] = widened(*tiles);
        }
        wide += TILE_BYTES;
    }
}

/*
 * @routine C0:21BE TextLoadFrameTiles
 */
void TextLoadFrameTiles(void)
{
    enum { FRAME_TILES = 28 };
    u8 wide[FRAME_TILES * 2 * 16];

    TextWidenFrameTiles(data.window_frame_tiles, FRAME_TILES, wide);
    video_tiles(TILES_MENU, 0, wide, FRAME_TILES * 2);
}

/* Half of a letter's rows as a tile, in both planes. The upper tile has two empty rows above them, the lower one below. */
static void make_tile(const LetterRows letter, int shift, bool lower, u8 tile[16])
{
    enum { HALF = FONT_ROWS / 2, MARGIN = 2 };

    memset(tile, 0, 16);
    for (int i = 0; i < HALF; i++) {
        u8 dots = (u8)(letter[lower ? HALF + i : i] >> shift);
        int row = lower ? i : i + MARGIN;

        tile[row * 2] = dots;
        tile[row * 2 + 1] = dots;
    }
}

/*
 * @routine C0:2366 TextLettersToTiles
 * @routine C0:2387 TextLetterToTiles
 * @routine_jp C0:268B TextLetterToFourTiles
 * @routine C0:23AD TextLetterMargins
 * WHAT IT DOES: Makes the tiles of a line's letters. The layer shows two tiles side by side in a cell, an upper pair and a
 * lower one: two American letters, or one Japanese one, whose halves they are.
 */
static void letters_to_tiles(const LetterRows letters[LINE_LETTERS], u8 tiles[LINE_TILES][16])
{
    enum { CELL_TILES = 4 };

    for (int tile = 0; tile < LINE_TILES; tile++) {
        int cell = tile / CELL_TILES;
        bool lower = tile % CELL_TILES >= 2, right = tile % 2 == 1;

        if (japanese)
            make_tile(letters[cell], right ? 0 : 8, lower, tiles[tile]);
        else
            make_tile(letters[cell * 2 + right], 0, lower, tiles[tile]);
    }
}

void MenuTextBegin(const u8 *codes)
{
    g.text_pointer = codes;
    g.menu_text_ended = false;
    text.font_page = 0;
    text.line_shown = 0;
}

/*
 * @routine C0:2354 TextMakeMenuLineUs
 * @routine_jp C0:266E TextMakeMenuLine
 */
int MenuTextLine(int first_tile, int tiles)
{
    LetterRows letters[LINE_LETTERS];
    u8 made[LINE_TILES][16];

    if (tiles > LINE_TILES)
        TextFail("a line of a menu has too many tiles:", tiles);
    text.state = (TextState){ 0 };
    text.line_letters = LINE_LETTERS;
    TextReadLine();
    TextLoadLetters(letters);
    letters_to_tiles(letters, made);
    video_tiles(TILES_MENU, first_tile, made, tiles);
    return text.count;
}

/*
 * @routine C0:2227 TextMakeLabels
 * WHAT IT DOES: Makes the tiles of a screen's title and labels, a line each, one behind the other; returns the next free tile.
 */
static int make_labels(void)
{
    const bool start = g.menu_screen == MENU_SCREEN_GAME_SELECT;
    int tile = FIRST_LABEL_TILE;

    MenuTextBegin(start ? StartScreenWords() : data_at(SET_MENU_TEXTS, data.menu_screens[g.menu_screen].texts));
    do
        tile += MenuTextLine(tile, LINE_TILES) * TILES_A_LETTER;
    while (!g.menu_text_ended);
    return tile;
}

/*
 * @routine C0:2293 TextMakeHelp
 * WHAT IT DOES: Makes the tiles of a screen's help text behind those of its labels.
 * HOW: The lines take 0x40 and 0x38 tiles in turns, the first sixteen of a grid of letters 0x40 and 0x14.
 */
static void make_help(int tile)
{
    enum { NO_HELP = 0xFF, GRID_LINES = 16 };
    const u8 *for_touch;
    int lines = 0;

    if (g.help_text == NO_HELP)
        return;
    for_touch = TouchHelp(g.help_text);
    MenuTextBegin(for_touch != NULL ? for_touch : data_at(SET_MENU_TEXTS, data.menu_help_texts[g.help_text]));
    do {
        bool second = lines % 2 == 1;

        MenuTextLine(tile, LINE_TILES);
        if (g.menu_letter_grid)
            tile += second ? 0x14 : 0x40;
        else
            tile += second ? 0x38 : 0x40;
        lines++;
        if (lines == GRID_LINES)
            g.menu_letter_grid = false;
    } while (!g.menu_text_ended);
}

/* A label that names a button, or what the cross does: the player who plays by touch has neither. Only on the screen for the controller the
   buttons themselves are what is chosen. */
static bool tells_a_button(int cell, bool in_run)
{
    enum { BUTTONS_COLUMN = 17 };

    if (!told_flag(g.menu_pad, TOLD_BY_TOUCH))
        return false;
    switch (g.menu_screen) {
    case MENU_SCREEN_SAVE_FILE: case MENU_SCREEN_LOAD_FILE: case MENU_SCREEN_CONTROLLER_EDIT:
        return in_run;
    case MENU_SCREEN_WINDOW_EDIT:
        return in_run || cell % ROW == BUTTONS_COLUMN;
    default:
        return false;
    }
}

/* A letter of a label: two tiles wide, two high. */
static void put_label(int cell, u8 tile)
{
    if (cell < 0 || cell + ROW >= COUNT(g.menu_tilemap))
        TextFail("a menu's label leaves the map at cell", cell);
    g.menu_tilemap[cell] = IN_FRONT | tile;
    g.menu_tilemap[cell + ROW] = IN_FRONT | (u8)(tile + 2);
}

/*
 * @routine C0:23CF TextPlaceLabels
 * WHAT IT DOES: Puts the labels into the map: single letters, then runs.
 * HOW: The windows' insides go on from the tile behind the last run; without a run, or with a tile 0x20 there, from the first
 * label's.
 */
static void place_labels(const u8 *at)
{
    enum { NO_RUN = 0x20 };
    u8 tile = NO_RUN;

    for (; *at != 0; at += 3)
        if (!tells_a_button(data_u16(at + 1), false))
            put_label(data_u16(at + 1), *at);
    at++;
    for (; *at != 0; at += 4) {
        int cell = data_u16(at + 2);

        tile = at[1];
        for (int i = 0; i < at[0]; i++, tile += 4)
            if (!tells_a_button(cell + i, true))
                put_label(cell + i, tile);
    }
    g.menu_next_tile = IN_FRONT | (tile == NO_RUN ? FIRST_LABEL_TILE : tile);
}

/*
 * @routine C0:2985 TextHideMagicLabel
 * WHAT IT DOES: On the hero's weapon skill screen removes the label that leads to the magic skills: he has no magic.
 * HOW: Behind the label is the picture of the button for it. Who plays by touch has a control for that on either skill screen.
 */
static void hide_magic_label(void)
{
    const bool on_skills = g.menu_screen == MENU_SCREEN_WEAPON_SKILL || g.menu_screen == MENU_SCREEN_MAGIC_SKILL;
    const int LONGER = !japanese && g.menu_screen == MENU_SCREEN_MAGIC_SKILL;           /* the other label, by a cell in front */
    const int CELL = japanese ? 0x35 : 0x34, CELLS = japanese ? 9 : 10, BLANK = 0x1414;

    if (!(on_skills && told_flag(g.menu_pad, TOLD_BY_TOUCH)) && (g.menu_screen != MENU_SCREEN_WEAPON_SKILL || g.menu_character != 0))
        return;
    for (int cell = CELL - LONGER; cell < CELL + CELLS; cell++) {
        g.menu_tilemap[cell] = BLANK;
        g.menu_tilemap[cell + ROW] = BLANK;
    }
}

/*
 * @routine C0:21F9 MenuDrawMap
 * HOW: The labels first, then the windows, whose insides take the help text's tiles in the order they were made. Beneath all of the
 * window edit screen lies its sample.
 */
void MenuDrawMap(void)
{
    enum { STATUS_TILE = 0x0184 };
    static const u8 no_labels[] = { 0, 0 };
    const MenuScreen *screen = &data.menu_screens[g.menu_screen];
    const bool start = g.menu_screen == MENU_SCREEN_GAME_SELECT;

    MenuClearBuffers();
    if (g.menu_screen == MENU_SCREEN_WINDOW_EDIT)
        MenuDrawWindowSample();
    place_labels(start ? no_labels : data_at(SET_MENU_LAYOUTS, screen->labels));
    if (g.menu_screen == MENU_SCREEN_STATUS)
        g.menu_next_tile = IN_FRONT | STATUS_TILE;
    WindowDrawList(start ? StartScreenWindows() : data_at(SET_MENU_LAYOUTS, screen->windows));
    hide_magic_label();
    MenuSendTileMap();
}

/*
 * @routine C0:21DB MenuDrawScreen
 * HOW: The Japanese name screen has its letters laid out in two halves. A screen that lists the saved games has their lines made
 * here too.
 */
void MenuDrawScreen(void)
{
    int tile = make_labels();

    if (japanese && g.menu_screen == MENU_SCREEN_NAME_ENTRY)
        g.menu_letter_grid = true;
    make_help(tile);
    if (g.menu_files_wanted) {
        g.menu_files_wanted = false;
        SaveDrawList();
    }
    MenuDrawMap();
}

/*
 * @routine C0:29A5 TextMakeMemberName
 */
void TextMakeMemberName(void)
{
    const int FIRST_TILE = japanese ? 0x68 : 0x6C, TILES = 24;
    static KEEP u8 name[] = { TEXT_PERSON_NAME, 0, 0 };

    name[1] = g.menu_character;
    MenuTextBegin(name);
    MenuTextLine(FIRST_TILE, TILES);
}
