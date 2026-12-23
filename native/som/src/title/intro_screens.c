/* The intro's text layer: the two whole screens, and the lines written into it one by one. */
#include "title/intro.h"

#include <string.h>

#include "video/video.h"

enum { LETTERS = 128, BLANK = 0x60, IN_FRONT = 0x2000 };

static KEEP_HERE u16 words[TITLE_ROWS][TITLE_COLUMNS];
static KEEP_HERE u16 look;           /* what every word has beside its tile: the palette, and the place in front */

/* Loads what the flyers are made of. Of the sprites' palettes all eight are taken: the last one is theirs. */
static void load_flyers(void)
{
    enum { SPRITE_PALETTES = 8 };
    int palette = 0;

    for (int i = 0; i < 8; i++)
        palette = TitlePaletteTake(SPRITE_PALETTES);
    TitlePaletteLoad(palette, 8, COUNT(title_tables()->flyer_colours), title_tables()->flyer_colours);
    TitlePaletteSend(palette);
    video_tiles(TILES_SPRITES, 0, data_at(SET_TITLE_FLYER_TILES, 0), FLYER_SPRITES);
}

/*
 * @routine E0:CDBF TitleIntroScreenInit
 * @routine E0:9716 TitleTextTilemapTail
 * WHAT IT DOES: Gets the intro's text layer ready, layer 2: letters, colours, an empty map; and the flyers' tiles and
 * colours. The screen becomes one with a layer of 256 colours for the scenery.
 */
void TitleIntroScreenInit(void)
{
    int palette;

    picture.mode = 3;
    picture.text_in_front = false;
    video_tiles(TILES_TITLE_2, 0, data_at(SET_TITLE_LETTERS, 0), LETTERS);

    palette = TitlePaletteTake(0);
    TitlePaletteLoad(palette, 1, COUNT(title_tables()->text_colours), title_tables()->text_colours);
    TitlePaletteSend(palette);
    look = (u16)(palette << 10 | IN_FRONT);

    memset(words, 0, sizeof words);
    video_map_fill(MAP_TITLE_2, 0);
    picture.scroll[1].x = 0;
    picture.scroll[1].y = 0;
    load_flyers();
    picture.main |= SHOW_2;
}

void TitleTextSend(void)
{
    video_map(MAP_TITLE_2, 0, 0, TITLE_COLUMNS, TITLE_ROWS, words[0]);
}

/*
 * @routine E0:CD82 TitleIntroShowScreen
 * WHAT IT DOES: Puts up one of the two whole screens: the logo with the copyright lines, or the presenter's name.
 */
void TitleIntroShowScreen(IntroScreen screen)
{
    for (int row = 0; row < TITLE_ROWS; row++)
        for (int column = 0; column < TITLE_COLUMNS; column++)
            words[row][column] = look | title_tables()->screens[screen][row][column];
    TitleTextSend();
}

void TitleTextRowsUp(int first, int rows)
{
    memmove(words[first], words[first + 1], (size_t)rows * sizeof words[0]);
}

/* Puts a tile into the map; what stands beside its number stays as it is. */
static void put_tile(int row, int column, u8 tile)
{
    words[row][column] = (words[row][column] & 0xFF00) | tile;
}

void TitleTextBlankLine(int row)
{
    for (int column = 0; column < TITLE_COLUMNS; column++)
        put_tile(row, column, BLANK);
}

/*
 * @routine E0:8820 TitleTextWriteLine
 * WHAT IT DOES: Writes one line of text over the whole width.
 */
const u8 *TitleTextWriteLine(const u8 *text, int row)
{
    int column = *text++;

    if (column == 0)
        return NULL;
    TitleTextBlankLine(row);
    for (; *text != 0; text++)
        put_tile(row, column++, *text == ' ' ? BLANK : *text);
    return text + 1;
}
