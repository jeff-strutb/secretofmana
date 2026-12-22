/* The sky in the show of Flammie's coming: its colour line by line, the sun and the clouds. */
#include "mode7/flammie_parts.h"

#include "data/data.h"
#include "video/video.h"

enum { SKY_BOTTOM = 0x320, SCREEN_LINES = 224 };

/*
 * @routine C6:41F6 FlightFlammieSkyLines
 * WHAT IT DOES: Shows the sky above and black below.
 * HOW: A mistake of the original that shows: with nothing climbed yet its table is empty, so the first two frames are not
 * black but all sky.
 */
void FlightFlammieSkyLines(int climbed, u16 sky)
{
    video_line_colours_clear();
    if (climbed == 0)
        return;
    for (int line = 0; line < SCREEN_LINES; line++)
        video_line_colour(line, 0, line < climbed ? sky : 0);
}

/* Where a thing in the sky is on the screen, -1 while it is above or below. One cut by the upper edge counts as above. */
static int find_line(int place, int view)
{
    int line = place - view;
    return line >= 0 && line < SCREEN_LINES ? line : -1;
}

/* A cloud in the game's data: column, then its line of the sky. */
typedef struct Cloud { u8 column; u16le place; } Cloud;
enum { CLOUDS = 8 };

/*
 * @routine C6:4285 FlightFlammieDrawSky
 * WHAT IT DOES: Draws the sun and the sixteen clouds where the view has got to.
 * HOW: The upper edge of the view lies at line $320 of the sky less the lines climbed. The sun is four large sprites, a
 * wide cloud four small ones, a round cloud a large one.
 */
void FlightFlammieDrawSky(int climbed)
{
    enum { SUN_PLACE = 0xD0, SUN_COLUMN = 0xB4, SUN_HALF = 16, WIDE_PARTS = 4, WIDE_TILE = 4, ROUND_TILE = 8 };
    const Cloud *wide = (const Cloud *)data.flammie_wide_clouds;
    const Cloud *round = (const Cloud *)data.flammie_round_clouds;
    int view = SKY_BOTTOM - climbed;

    FlightFlammieSpritesBegin();
    int line = find_line(SUN_PLACE, view);
    if (line >= 0) {
        FlightFlammieAddSprite(SUN_COLUMN, (u8)line, 0x00, true);
        FlightFlammieAddSprite(SUN_COLUMN + SUN_HALF, (u8)line, 0x02, true);
        FlightFlammieAddSprite(SUN_COLUMN + SUN_HALF, (u8)(line + SUN_HALF), 0x22, true);
        FlightFlammieAddSprite(SUN_COLUMN, (u8)(line + SUN_HALF), 0x20, true);
    }
    for (int i = 0; i < CLOUDS; i++) {
        line = find_line(wide[i].place, view);
        if (line < 0)
            continue;
        for (int part = 0; part < WIDE_PARTS; part++)
            FlightFlammieAddSprite((u8)(wide[i].column + 8 * part), (u8)line, (u8)(WIDE_TILE + part), false);
    }
    for (int i = 0; i < CLOUDS; i++) {
        line = find_line(round[i].place, view);
        if (line >= 0)
            FlightFlammieAddSprite(round[i].column, (u8)line, ROUND_TILE, true);
    }
}
