/* party_health.c: the status line at the foot of the screen, each hero's hit points in it, and what is behind them. */
#include "engine/party_health.h"

#include "plus/plus.h"
#include "plus/status_line.h"
#include "video/video.h"

enum { MAP_WIDTH = 32 };

/*
 * @routine C1:E2E5 ScreenHealthClearLine
 * WHAT IT DOES: Empties the status line: the three lowest rows of the text's map.
 */
void ScreenHealthClearLine(void)
{
    enum { FIRST_ROW = 25, ROWS = 3 };
    static const u16 empty[ROWS * MAP_WIDTH];

    video_map(MAP_TEXT, 0, FIRST_ROW, MAP_WIDTH, ROWS, empty);
}

/*
 * @routine C1:E2FE ScreenHealthResetGauges
 * WHAT IT DOES: Sets up the three heroes' parts of the status line afresh: no gauge, and no place.
 */
void ScreenHealthResetGauges(void)
{
    enum { TILE_NO_LEVEL = 0x17, TILE_SKILL = 0x28 };

    for (int i = 0; i < HEROES; i++)
        g.gauges[i] = (HeroGauge){ .level_tile = TILE_NO_LEVEL, .skill_tile = TILE_SKILL };
}

enum { DIGITS = 3 };

/*
 * @routine C1:E390 ScreenHealthNumber
 * @routine C1:E3FA ScreenDivideByTen
 * WHAT IT DOES: Makes the tiles of a number of up to three digits. Zeros in front are blanks, which stand in front of a first
 * number and behind a second one, so that both are close to the stroke.
 */
static void ScreenHealthNumber(u8 tiles[DIGITS], int number, bool blanks_behind)
{
    enum { TILE_DIGIT_0 = 0x08, TILE_BLANK = 0x13 };
    const u8 digits[DIGITS] = { (u8)(number / 100), number / 10 % 10, number % 10 };
    int blanks = number >= 100 ? 0 : number >= 10 ? 1 : 2;

    for (int i = 0; i < DIGITS; i++)
        tiles[i] = TILE_BLANK;
    for (int i = blanks; i < DIGITS; i++)
        tiles[blanks_behind ? i - blanks : i] = (u8)(TILE_DIGIT_0 + digits[i]);
}

/*
 * @routine C1:E339 ScreenHealthWrite
 * @routine C1:E326 ScreenHealthShow
 * @routine C1:E369 ScreenHealthWriteHero
 * WHAT IT DOES: Writes "hit points / most hit points" for every hero who has a place in the status line. Nothing before the
 * first value of the story is set.
 */
void ScreenHealthWrite(void)
{
    enum { FIRST_ROW = 23, TILE_SLASH = 0x12, SECOND = DIGITS + 1 };

    if (g.event_flags[0] == 0)
        return;
    for (int i = 0; i < HEROES; i++) {
        int column = g.gauges[i].column;
        u8 tiles[DIGITS + 1 + DIGITS];

        if (column == 0)
            continue;
        if (plus_game()) {
            plus_status_hit_points(i);
            continue;
        }
        ScreenHealthNumber(tiles, g.actors[i].hit_points, false);
        tiles[DIGITS] = TILE_SLASH;
        ScreenHealthNumber(&tiles[SECOND], g.actors[i].hit_points_most, true);
        video_map_tiles(MAP_TEXT, column % MAP_WIDTH, FIRST_ROW + column / MAP_WIDTH, COUNT(tiles), 1, tiles);
    }
}
