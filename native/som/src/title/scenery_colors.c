/* The scenery's 232 colours: unpacking them, sending them, and finding the one nearest to a dot's colour. */
#include "title/scenery.h"

#include <string.h>

#include "video/video.h"

enum { RED, GREEN, BLUE, PARTS };
enum { COLOURS = 232, FIRST_COLOUR = 15, BRIGHTEST = 31 };

static KEEP_HERE u8 colours[COLOURS][PARTS]; /* 0 to 31 each */

/* The colour cube: the number of a colour, or 0, for 16 reds, greens and blues. */
static KEEP_HERE u8 cube[16][16][16];        /* by blue, green, red */

/*
 * @routine E0:83AD TitleSceneryReadColors
 * @routine E0:837E TitleSceneryReadPart
 * WHAT IT DOES: Unpacks the colours: all reds, all greens, all blues, each as the difference from the colour before.
 */
void TitleSceneryReadColors(TitleBits *reader)
{
    for (int part = 0; part < PARTS; part++) {
        int value = 0;

        for (int i = 0; i < COLOURS; i++) {
            value += TitleBitsReadNumber(reader);
            colours[i][part] = (u8)value;
        }
    }
}

/*
 * @routine E0:83E2 TitleColorCubePlace
 * WHAT IT DOES: Tells where in the cube a colour belongs: by bits 1 to 4 of each part. A dot's parts can be above 31, by
 * the mistake TitleBlockColor has; what is above is cut off here, as in the original.
 */
static u8 *TitleColorCubePlace(u8 red, u8 green, u8 blue)
{
    return &cube[blue >> 1 & 15][green >> 1 & 15][red >> 1 & 15];
}

/*
 * @routine E0:8444 TitleColorCubeMark
 * WHAT IT DOES: Writes the number of every colour into the cube at one distance from the colour itself.
 * HOW: A place that has a number already stays: that one was nearer.
 */
static void TitleColorCubeMark(const int distance[PARTS])
{
    for (int i = 0; i < COLOURS; i++) {
        int red = colours[i][RED] + distance[RED];
        int green = colours[i][GREEN] + distance[GREEN];
        int blue = colours[i][BLUE] + distance[BLUE];
        u8 *place;

        if (red < 0 || red > BRIGHTEST || green < 0 || green > BRIGHTEST || blue < 0 || blue > BRIGHTEST)
            continue;
        place = TitleColorCubePlace((u8)red, (u8)green, (u8)blue);
        if (*place == 0)
            *place = (u8)(FIRST_COLOUR + i);
    }
}

/*
 * @routine E0:84EB TitleColorCubeMarkSigns
 * WHAT IT DOES: Marks the cube at one distance in all eight directions.
 * HOW: The original leaves out a direction that is the same as one before it, since a part is 0. To mark the same places
 * again changes nothing.
 */
static void TitleColorCubeMarkSigns(int red, int green, int blue)
{
    for (int signs = 0; signs < 8; signs++) {
        TitleColorCubeMark((const int[PARTS]){
            signs & 1 ? -red : red,
            signs & 2 ? -green : green,
            signs & 4 ? -blue : blue,
        });
    }
}

/*
 * @routine E0:8621 TitleColorCubeFill
 * @routine E0:8577 TitleColorCubeMarkOrders
 * @routine E0:8607 TitleColorCubeClear
 * WHAT IT DOES: Fills the cube around the colours, so that most dots of the scenery find theirs by one look.
 * HOW: A table has eight distances, the nearest first. Each is used with its three parts in turn as red, green and blue.
 */
void TitleColorCubeFill(void)
{
    memset(cube, 0, sizeof cube);
    for (int i = 0; i < COUNT(title_tables()->colour_distances); i++) {
        const u8 *distance = title_tables()->colour_distances[i];

        TitleColorCubeMarkSigns(distance[0], distance[1], distance[2]);
        TitleColorCubeMarkSigns(distance[2], distance[0], distance[1]);
        TitleColorCubeMarkSigns(distance[1], distance[2], distance[0]);
    }
}

/*
 * @routine E0:8686 TitleScenerySendColors
 * @routine E0:8411 TitleColorPack
 * WHAT IT DOES: Sends the colours to places 15 to 246 of the screen's palette.
 */
void TitleScenerySendColors(void)
{
    u16 words[COLOURS];

    for (int i = 0; i < COLOURS; i++)
        words[i] = (u16)(colours[i][RED] | colours[i][GREEN] << 5 | colours[i][BLUE] << 10);
    video_colours(FIRST_COLOUR, COLOURS, words);
}

static int square(int n) { return n * n; }

/*
 * @routine E0:86F1 TitleColorNearest
 * WHAT IT DOES: Finds the colour nearest to a given one; the first of equals counts. Only one whose squares add up to less
 * than 255 counts, and if there is none the number is 0, which shows what lies behind.
 * HOW: The original sets only the low byte of that limit. The high one is what its stack happens to hold; 0 is taken here.
 */
static u8 TitleColorNearest(u8 red, u8 green, u8 blue)
{
    int nearest = 255;
    u8 number = 0;

    for (int i = 0; i < COLOURS; i++) {
        int sum = square(colours[i][RED] - red) + square(colours[i][GREEN] - green) + square(colours[i][BLUE] - blue);

        if (sum < nearest) {
            nearest = sum;
            number = (u8)(FIRST_COLOUR + i);
        }
    }
    return number;
}

/*
 * @routine E0:87C9 TitleColorNumber
 * WHAT IT DOES: Gives the number of the colour for a dot. Only a place of the cube without a number is searched for, and
 * then has one.
 */
u8 TitleColorNumber(u8 red, u8 green, u8 blue)
{
    u8 *place = TitleColorCubePlace(red, green, blue);

    if (*place == 0)
        *place = TitleColorNearest(red, green, blue);
    return *place;
}
