/* The title program's colours: sixteen palettes, taken one by one and never given back while the program runs. */
#include "title/program.h"

#include <string.h>

#include "video/video.h"

enum { PALETTES = 16, COLOURS = 16, HALF = 8 };

static KEEP_HERE u16 palettes[PALETTES][COLOURS];
static KEEP_HERE bool taken[PALETTES];

/*
 * @routine E0:BB67 TitlePaletteInit
 */
void TitlePaletteInit(void)
{
    memset(palettes, 0, sizeof palettes);
    memset(taken, 0, sizeof taken);
}

/*
 * @routine E0:BBAB TitlePaletteTake
 */
int TitlePaletteTake(int first)
{
    for (int palette = first; palette < first + HALF; palette++) {
        if (!taken[palette]) {
            taken[palette] = true;
            return palette;
        }
    }
    return -1;
}

/*
 * @routine E0:BC9A TitlePaletteLoad
 */
void TitlePaletteLoad(int palette, int first, int count, const u16le *colours)
{
    for (int i = 0; i < count; i++)
        palettes[palette][first + i] = colours[i];
}

void TitlePaletteSendPart(int palette, int first, int count)
{
    video_colours(palette * COLOURS + first, count, &palettes[palette][first]);
}

/*
 * @routine E0:BBFE TitlePaletteSend
 */
void TitlePaletteSend(int palette)
{
    TitlePaletteSendPart(palette, 0, COLOURS);
}

#if JP
/*
 * @routine E0:BDA7 TitlePaletteTurnUp
 */
void TitlePaletteTurnUp(int palette, int first, int last)
{
    u16 *colours = palettes[palette];
    u16 kept = colours[last];

    if (last <= first)
        return;
    for (int i = last; i > first; i--)
        colours[i] = colours[i - 1];
    colours[first] = kept;
}
#endif
