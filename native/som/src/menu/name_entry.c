/*
 * name_entry.c: the screen where a character gets a name.
 *
 * The table of letters lies on the map from GRID_ROW and GRID_COLUMN on. A letter takes two cells, one over the other,
 * whose tile numbers are two apart, and the letters' numbers count up with the tiles.
 */
#include "menu/name_entry.h"

#include "data/data.h"
#include "input/told.h"
#include "input/typing.h"
#include "menu/menu_setup.h"
#include "menu/menu_sprites.h"
#include "menu/menu_text.h"
#include "menu/menu_transfer.h"
#include "menu/party_records.h"
#include "menu/save_screen.h"
#include "menu/text_choice.h"
#include "system/state.h"
#include "system/language.h"

enum { HELP_NAME = 3, SOUND_REFUSED = 3, SOUND_NAME_DONE = 7 };
enum { MAP_COLUMNS = 32, GRID_ROW = 9, GRID_COLUMN = 3, NAME_ROW = 3, NAME_COLUMN = 9 };
enum { NAME_LETTERS = 6, TILES_A_LETTER = 4 };
#define FIRST_LETTER_TILE (japanese ? 0x2050 : 0x2058)

/* Where the frame can stand, in dots; one letter is 8 wide, a line 16 high. The English table has one line. */
#define FRAME_LEFT (japanese ? 0x10 : 0x13)
#define FRAME_FAR_RIGHT (japanese ? 0xD8 : 0xDB)
#define FRAME_TOP (japanese ? 0x48 : 0x60)
enum { FRAME_RIGHT_END = 0xE0, FRAME_BOTTOM = 0xC8, FRAME_BOTTOM_END = 0xD0 };
enum { GRID_X = 0x10, GRID_Y = 0x48, COLUMN_DOTS = 8, LINE_DOTS = 16 };

/* g.menu_pad_wait: the pads are looked at when it has counted up to 4 */
enum { WAIT_ONE_FRAME = 3, WAIT_FIRST_REPEAT = -14 };

/* the name typed so far: the tile word of each letter */
static KEEP struct {
    int length;
    u16 tile[NAME_LETTERS];
} typed;

/* ---- the screen ---- */

/*
 * @routine C7:5148 NameEntryPutSprite
 * WHAT IT DOES: Writes one corner of the frame.
 */
static void put_corner(int which, int x, int y, u16 look)
{
    g.menu_sprites[which] = (Sprite){ .x = (s16)x, .y = (s16)y, .look = look };
}

/*
 * @routine C7:503D NameEntryPlaceFrame
 * WHAT IT DOES: Puts the four corners of the frame round the chosen place.
 * HOW: One picture, turned over: at the place, 14 dots right of it, 8 lines below that, and back left.
 */
void NameEntryPlaceFrame(int x, int y)
{
    enum { WIDE = 14, HIGH = 8, CORNER = 0x3021, ACROSS = 0x4000, DOWN = 0x8000 };

    put_corner(0, x, y, CORNER | DOWN);
    put_corner(1, x + WIDE, y, CORNER | DOWN | ACROSS);
    put_corner(2, x + WIDE, y + HIGH, CORNER | ACROSS);
    put_corner(3, x, y + HIGH, CORNER);
    g.menu_sprites_changed = true;
}

/* Puts one letter of the Japanese table on the map. */
static void lay_letter(int row, int column)
{
    g.menu_tilemap[row * MAP_COLUMNS + column] = g.menu_next_tile;
    g.menu_tilemap[(row + 1) * MAP_COLUMNS + column] = (u16)(g.menu_next_tile + 2);
    g.menu_next_tile += TILES_A_LETTER;
}

/*
 * @routine_jp C7:5040 NameEntryLayLetters
 * WHAT IT DOES: Puts the table of letters on the map.
 * HOW: Eight lines of 21 letters with gaps after the 5th, 10th, 15th and 20th, two cells wide after the 10th; then a line of
 * 27 without a gap that starts a cell further left.
 */
static void lay_letters(void)
{
    enum { LINES = 8, LETTERS = 21, LAST_LINE_LETTERS = 27 };

    for (int line = 0; line < LINES; line++) {
        int column = GRID_COLUMN;

        for (int n = 1; n <= LETTERS; n++) {
            lay_letter(GRID_ROW + line * 2, column++);
            if (n == 10)
                column += 2;
            else if (n % 5 == 0)
                column++;
        }
    }
    for (int n = 0; n < LAST_LINE_LETTERS; n++)
        lay_letter(GRID_ROW + LINES * 2, GRID_COLUMN - 1 + n);
    MenuSendTileMap();
}

/*
 * @routine C7:5000 NameEntryOpen
 * WHAT IT DOES: Opens the screen where a character's name is typed, with no letters yet and the frame round the first
 * letter of the table.
 */
void NameEntryOpen(void)
{
    MenuFindLeadingPlayer();
    g.help_text = HELP_NAME;
    MenuDrawScreen();
    MenuLoadSpriteGraphics();
    MenuSpritesHideAll();
    MenuShowMember();
    g.menu_frame_x = FRAME_LEFT;
    g.menu_frame_y = FRAME_TOP;
    NameEntryPlaceFrame(g.menu_frame_x, g.menu_frame_y);
    if (japanese)
        lay_letters();
    MenuSendSprites();
    MenuFinishOpen();
    typed.length = 0;
}

/* ---- the name ---- */

/* The code of a letter of the Japanese table, behind its page if it has one: the codes that go into the name, one or two.
   The table is packed: a byte below $7E is a count of letters that follow and have a page, $7F is skipped, any other byte
   is a letter by itself. */
static int put_kana_codes(u8 *to, int letter)
{
    enum { SKIPPED = 0x7F, FIRST_SINGLE = 0x7E, PAGE = 0x60 };
    const u8 *at = data.name_letters_packed;

    for (;;) {
        u8 code = *at++;

        if (code < FIRST_SINGLE) {
            int count = (code & 7) + 1;

            if (letter < count) {
                to[0] = PAGE;
                to[1] = at[letter];
                return 2;
            }
            letter -= count;
            at += count;
        } else if (code != SKIPPED) {
            if (letter == 0) {
                to[0] = code;
                return 1;
            }
            letter--;
        }
    }
}

/* The English table has two codes for each letter of the screen, the letter's and a blank. */
static int put_letter_codes(u8 *to, int letter)
{
    if (japanese)
        return put_kana_codes(to, letter);
    to[0] = data.name_letter_table[letter * 2];
    return 1;
}

/*
 * @routine C7:507F NameEntryStoreName
 * WHAT IT DOES: Makes the letters typed the character's name, and has his record built.
 */
static void store_name(void)
{
    u8 *name = g.names[g.menu_member];
    int length = 0;

    for (int i = 0; i < COUNT(g.names[0]); i++)
        name[i] = 0;
    for (int i = 0; i < typed.length; i++)
        length += put_letter_codes(name + length, (typed.tile[i] - FIRST_LETTER_TILE) / TILES_A_LETTER);
    StatusHeroBuild(&g.actors[g.menu_member]);
}

/*
 * @routine C7:5181 NameEntryCompareNames
 * WHAT IT DOES: Tells whether two characters have the same name.
 */
static bool same_name(int one, int other)
{
    for (int i = 0; i < COUNT(g.names[0]); i++) {
        if (g.names[one][i] != g.names[other][i])
            return false;
    }
    return true;
}

/*
 * @routine C7:5162 NameEntryCheckUnique
 * WHAT IT DOES: Tells whether no other character has the name just typed.
 */
static bool name_is_unique(void)
{
    for (int other = 0; other < HEROES; other++) {
        if (other != g.menu_member && same_name(g.menu_member, other))
            return false;
    }
    return true;
}

/*
 * @routine C7:50E0 NameEntryPickLetter
 * WHAT IT DOES: Finds the tile word of the letter in the frame; 0 where the table has a gap.
 */
static u16 picked_letter(void)
{
    int row = GRID_ROW + (g.menu_frame_y - GRID_Y) / COLUMN_DOTS;
    int column = GRID_COLUMN + (g.menu_frame_x - GRID_X) / COLUMN_DOTS;

    return g.menu_tilemap[row * MAP_COLUMNS + column];
}

/*
 * @routine C7:5124 NameEntryDrawLetter
 * @routine C7:5119 NameEntryEraseLetter
 * WHAT IT DOES: Draws a letter of the name, or empties its place.
 */
static void draw_letter(int place, u16 upper, u16 lower)
{
    u16 *cell = &g.menu_tilemap[NAME_ROW * MAP_COLUMNS + NAME_COLUMN + place];

    cell[0] = upper;
    cell[MAP_COLUMNS] = lower;
    g.menu_map_changed = true;
}

/* ---- a finger ---- */

/* The number of the nearest place, and false when it is too far beyond the first or the last. */
static bool nearest(int from_first, int apart, int last, int *place)
{
    const int beyond = 12;

    if (from_first < -beyond || from_first > last * apart + beyond)
        return false;
    *place = (from_first + apart / 2) / apart;
    if (from_first < 0)
        *place = 0;
    if (*place > last)
        *place = last;
    return true;
}

/* The American table is a single line, which may be touched from below too: so the finger does not hide it. */
bool MenuNameFrameTo(int x, int y)
{
    enum { MIDDLE_X = 11, MIDDLE_Y = 8, ABOVE = 20, BELOW = 44 };
    int column, line = 0;

    if (!nearest(x - MIDDLE_X - FRAME_LEFT, COLUMN_DOTS, (FRAME_FAR_RIGHT - FRAME_LEFT) / COLUMN_DOTS, &column))
        return false;
    y -= MIDDLE_Y + FRAME_TOP;
    if (japanese ? !nearest(y, LINE_DOTS, (FRAME_BOTTOM - FRAME_TOP) / LINE_DOTS, &line) : y < -ABOVE || y > BELOW)
        return false;
    column = FRAME_LEFT + column * COLUMN_DOTS;
    line = FRAME_TOP + line * LINE_DOTS;
    if (column == g.menu_frame_x && line == g.menu_frame_y)
        return true;
    g.menu_frame_x = (u8)column;
    g.menu_frame_y = (u8)line;
    NameEntryPlaceFrame(column, line);
    MenuSoundCursor();
    return true;
}

bool MenuNameIsAt(int x, int y)
{
    enum { LEFT = 48, RIGHT = 144, TOP = 8, BOTTOM = 56 };

    return x >= LEFT && x < RIGHT && y >= TOP && y < BOTTOM;
}

/* ---- the buttons ---- */

/* A button that was not held at the menu's last look. */
static bool newly_held(u16 button)
{
    return !(g.menu_pads_held_before[g.menu_pad] & button);
}

/* Puts the letter in the frame at the end of the name, which takes six. */
static void add_letter(void)
{
    u16 tile = picked_letter();

    if (typed.length == NAME_LETTERS || tile == 0)
        return;
    draw_letter(typed.length, tile, (u16)(tile + 2));
    typed.tile[typed.length++] = tile;
    MenuSoundConfirm();
}

/*
 * @routine C0:318E MenuNameAddLetter
 * WHAT IT DOES: B: puts the letter in the frame at the end of the name.
 */
void MenuNameAddLetter(void)
{
    if (newly_held(BUTTON_B))
        add_letter();
}

/*
 * @routine C0:31CC MenuNameRubOut
 * WHAT IT DOES: Takes the last letter of the name away, if there is one.
 */
static void rub_out(void)
{
    if (typed.length == 0)
        return;
    typed.length--;
    draw_letter(typed.length, 0, 0);
    MenuSoundCancel();
}

/*
 * @routine C0:31B6 MenuNameSelect
 * WHAT IT DOES: Select: takes the last letter away.
 */
void MenuNameSelect(void)
{
    if (newly_held(BUTTON_SELECT))
        rub_out();
}

/*
 * @routine C0:31C2 MenuNameY
 * WHAT IT DOES: Y: takes the last letter away.
 */
void MenuNameY(void)
{
    if (newly_held(BUTTON_Y))
        rub_out();
}

/* Takes the name and leaves the screen. An empty name and one that another character has are refused with a sound; the latter
   stands in the record all the same until another is typed. */
static void take_name(void)
{
    if (typed.length != 0) {
        store_name();
        if (name_is_unique()) {
            MenuSound(SOUND_NAME_DONE);
            g.menu_leave = true;
            return;
        }
    }
    MenuSound(SOUND_REFUSED);
}

/*
 * @routine C0:31E2 MenuNameDone
 * WHAT IT DOES: Start: takes the name and leaves the screen.
 */
void MenuNameDone(void)
{
    if (newly_held(BUTTON_START))
        take_name();
}

/* ---- a keyboard ---- */

/* The frame goes to each letter typed. The capitals lie side by side from the first column on, in the last line. */
void MenuNameObeyTyping(void)
{
    char key;

    while (!g.menu_leave && told_key(g.menu_pad, &key)) {
        if (key == TYPED_DONE) {
            take_name();
        } else if (key == TYPED_ERASE) {
            rub_out();
        } else if (key == ' ') {
            add_letter();
        } else if (key >= 'A' && key <= 'Z') {
            g.menu_frame_x = (u8)(FRAME_LEFT + (key - 'A') * COLUMN_DOTS);
            g.menu_frame_y = japanese ? FRAME_BOTTOM : FRAME_TOP;
            NameEntryPlaceFrame(g.menu_frame_x, g.menu_frame_y);
            add_letter();
        }
    }
}

/*
 * @routine C0:324A MenuNameRepeatPause
 * WHAT IT DOES: Makes the first step of a held direction wait longer before the next.
 */
static void pause_first_repeat(void)
{
    if (newly_held(BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN))
        g.menu_pad_wait = WAIT_FIRST_REPEAT;
}

/*
 * @routine C0:3230 MenuNameFrameToColumn
 * WHAT IT DOES: Puts the frame on a column and plays the cursor's sound, but not with up or down held as well.
 */
static void frame_to_column(int x)
{
    g.menu_frame_x = (u8)x;
    NameEntryPlaceFrame(g.menu_frame_x, g.menu_frame_y);
    if (!(g.pads_held[g.menu_pad] & (BUTTON_UP | BUTTON_DOWN)))
        MenuSoundCursor();
}

/*
 * @routine C0:3210 MenuNameLeftOrUp
 * @routine_jp C0:35D7 MenuNameLeft
 * WHAT IT DOES: Left: the frame goes one letter to the left, from the first column round to the last.
 */
void MenuNameLeft(void)
{
    int x = g.menu_frame_x - COLUMN_DOTS;

    pause_first_repeat();
    frame_to_column(x < FRAME_LEFT ? FRAME_FAR_RIGHT : x);
}

/*
 * @routine C0:3221 MenuNameRight
 * WHAT IT DOES: Right: the frame goes one letter to the right, from the last column round to the first.
 */
void MenuNameRight(void)
{
    int x = g.menu_frame_x + COLUMN_DOTS;

    pause_first_repeat();
    frame_to_column(x >= FRAME_RIGHT_END ? FRAME_LEFT : x);
}

/*
 * @routine_jp C0:35CC MenuNameFrameToLine
 * WHAT IT DOES: Puts the frame on a line and plays the cursor's sound.
 */
static void frame_to_line(int y)
{
    g.menu_frame_y = (u8)y;
    NameEntryPlaceFrame(g.menu_frame_x, g.menu_frame_y);
    MenuSoundCursor();
}

/* C0:3210 again, which goes up in the Japanese version.
   WHAT IT DOES: Up: the frame goes one line up, from the first round to the last. The English table has a single line. */
void MenuNameUp(void)
{
    if (!japanese) {
        MenuNameNoButton();
        return;
    }
    int y = g.menu_frame_y - LINE_DOTS;

    pause_first_repeat();
    frame_to_line(y < FRAME_TOP ? FRAME_BOTTOM : y);
}

/*
 * @routine_jp C0:35BD MenuNameDown
 * WHAT IT DOES: Down: the frame goes one line down, from the last round to the first.
 */
void MenuNameDown(void)
{
    if (!japanese) {
        MenuNameNoButton();
        return;
    }
    int y = g.menu_frame_y + LINE_DOTS;

    pause_first_repeat();
    frame_to_line(y >= FRAME_BOTTOM_END ? FRAME_TOP : y);
}

/*
 * @routine C0:3244 MenuNameNoButton
 * WHAT IT DOES: With no button held the next look at the pads is in the next frame.
 */
void MenuNameNoButton(void)
{
    g.menu_pad_wait = WAIT_ONE_FRAME;
}
