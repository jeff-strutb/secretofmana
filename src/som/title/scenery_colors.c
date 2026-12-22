/* The scenery's 232 colors: unpacking them, sending them, and finding the one nearest to a dot's color. */
#include "som.h"

/* A color, four bytes: red, green and blue, 0 to 31, and one that is not used. */
#define COLOR_RED   title_record_head
#define COLOR_GREEN (title_record_head + 1)
#define COLOR_BLUE  (title_record_head + 2)
enum { COLOR_BYTES = 4, PARTS = 3, NOT_A_PART = 0xE0 };

/* The palette's colors are numbers 15 to 246. A loop that counts them down has 247 less the number. */
enum { COLORS = 232, FIRST_COLOR = 15, PAST_LAST_COLOR = FIRST_COLOR + COLORS };

/* The color cube: a color number, or 0, for each of 16 reds, greens and blues. */
#define CUBE title_color_cube
enum { CUBE_ROOM = 0x8000 };

/* The room for the search, 52 bytes from the address in title_color_scratch. */
enum { SCRATCH_ROOM = 0x34, SIGNS_AT = 4, SIGNS = 8, ORDERS_AT = 0x24, OFFSET_AT = 0x30 };
enum { PALETTE_ROOM = 0x0400 };

/* A transfer. */
#define TRANSFER_FROM  (title_record_head + 2)
#define TRANSFER_BANK  (title_record_head + 4)
#define TRANSFER_BYTES (title_record_head + 5)
#define TRANSFER_TO    (title_record_head + 10)
enum { TRANSFER_COLORS = 2, GIVE_SOURCE_BACK = 8 };

/*
 * @routine E0:833E TitleSceneryColorsInit
 * WHAT IT DOES: Gets the memory for the scenery's colors.
 * HOW: 52 bytes for the search and 1 KB for the palette, both filled with 0.
 * WAITS: no.
 * Entry: A, whose high byte goes on to the memory routine. Exit: nothing.
 */
void TitleSceneryColorsInit(u16 a)
{
    wr16(title_color_scratch, TitleMemoryTakeFilled(W(HI(a), 0), SCRATCH_ROOM));
    wr16(title_scenery_colors, TitleMemoryTakeFilled(0x0000, PALETTE_ROOM));
}

/*
 * @routine E0:8363 TitleSceneryColorsFree
 * WHAT IT DOES: Gives back what TitleSceneryColorsInit took.
 * HOW: The two blocks one after the other.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSceneryColorsFree(void)
{
    TitleMemoryGive(rd16(title_color_scratch));
    TitleMemoryGive(rd16(title_scenery_colors));
}

/*
 * @routine E0:837E TitleSceneryReadPart
 * WHAT IT DOES: Unpacks one part, red, green or blue, of the scenery's colors.
 * HOW: The packed numbers are differences from one color to the next, starting from 0. They go to every
 * fourth byte.
 * WAITS: no.
 * Entry: how many colors in the low byte, the reader of the packed bits, where the first part goes. Exit: A,
 * of which only the high byte means anything: that of the address after the last color. Its low byte is the
 * last part.
 */
u16 TitleSceneryReadPart(u16 a, u16 reader, u16 to)
{
    u8 left = LO(a), part = 0;

    do {
        part = (u8)(LO(TitleBitsReadNumber(reader)) + part);
        wr8(title_record_head + to, part);
        to = (u16)(to + COLOR_BYTES);
        left--;
    } while (left != 0);
    return W(HI(to), part);
}

/*
 * @routine E0:83AD TitleSceneryReadColors
 * WHAT IT DOES: Unpacks the scenery's 232 colors.
 * HOW: First all reds, then all greens, then all blues.
 * WAITS: no.
 * Entry: the reader of the packed bits. Exit: nothing.
 */
void TitleSceneryReadColors(u16 reader)
{
    u16 part;

    for (part = 0; part < PARTS; part++) {
        u16 palette = rd16(title_scenery_colors);

        (void)TitleSceneryReadPart(COLORS, reader, (u16)(palette + part));
    }
}

/*
 * @routine E0:83E2 TitleColorCubePlace
 * WHAT IT DOES: Tells where in the color cube a color belongs.
 * HOW: The upper four bits of each part: red lowest, then green, then blue. The marking of the cube
 * comes with a color in bank 7F, TitleColorNumber with one in low memory.
 * WAITS: no.
 * Entry: the color's address and bank. Exit: its place in the cube.
 */
u16 TitleColorCubePlace(u16 color, u8 db)
{
    u32 at = AT(db, color);
    u16 red = rd16(at) & 0x1E;
    u16 green = rd16(at + 1) & 0x1E;
    u16 blue = rd16(at + 2) & 0x1E;

    return (u16)(red >> 1 | green << 3 | blue << 7);
}

/*
 * @routine E0:8411 TitleColorPack
 * WHAT IT DOES: Makes a color in three bytes into the word the hardware wants.
 * HOW: Five bits each: red lowest, then green, then blue.
 * WAITS: no.
 * Entry: the color's address in bank 7F. Exit: the word.
 */
u16 TitleColorPack(u16 color)
{
    u16 red = rd16(COLOR_RED + color) & 0x1F;
    u16 green = rd16(COLOR_GREEN + color) & 0x1F;
    u16 blue = rd16(COLOR_BLUE + color) & 0x1F;

    return (u16)(red | green << 5 | blue << 10);
}

/*
 * @routine E0:8444 TitleColorCubeMark
 * WHAT IT DOES: Writes the number of every color of the palette into the cube at one distance from the color
 * itself.
 * HOW: Adds the distance to each color. If a part comes out below 0 or above 31 the color is passed over; if
 * the place in the cube has a number already, that one was nearer and stays.
 * WAITS: no.
 * Entry: the distance's address in bank 7F: red, green, blue, with signs. Exit: how many places were filled.
 */
u16 TitleColorCubeMark(u16 distance)
{
    u16 sum = rd16(title_color_scratch);
    u16 color = rd16(title_scenery_colors);
    u16 filled = 0;
    u8 left;

    for (left = COLORS; left != 0; left--) {
        u16 part;

        for (part = 0; part < PARTS; part++) {
            u8 value = rd8(COLOR_RED + color + part);

            value = (u8)(value + rd8(COLOR_RED + distance + part));
            if ((value & NOT_A_PART) != 0) {
                break;
            }
            wr8(COLOR_RED + sum + part, value);
        }
        if (part == PARTS) {
            u16 place = TitleColorCubePlace(sum, 0x7F);

            if (rd8(CUBE + place) == 0) {
                wr8(CUBE + place, (u8)(PAST_LAST_COLOR - left));
                filled++;
            }
        }
        color = (u16)(color + COLOR_BYTES);
    }
    return filled;
}

/*
 * @routine E0:84AE TitleColorIsNew
 * WHAT IT DOES: Looks whether a distance is not yet in the list that ends with it.
 * HOW: Compares the three parts with those of every entry before it.
 * WAITS: no.
 * Entry: the distance's address in bank 7F, the list's. Exit: 1 if it is new, 0 if it is there already.
 */
u8 TitleColorIsNew(u16 distance, u16 entry)
{
    while (entry < distance) {
        u8 part = rd8(COLOR_RED + entry);

        if (part == rd8(COLOR_RED + distance)) {
            part = rd8(COLOR_GREEN + entry);
            if (part == rd8(COLOR_GREEN + distance)) {
                part = rd8(COLOR_BLUE + entry);
                if (part == rd8(COLOR_BLUE + distance)) {
                    return 0;
                }
            }
        }
        entry = (u16)(entry + COLOR_BYTES);
    }
    return 1;
}

/*
 * @routine E0:84EB TitleColorCubeMarkSigns
 * WHAT IT DOES: Marks the cube at one distance in all directions.
 * HOW: Turns the signs of the three parts in the eight ways there are. A way that gives a distance already
 * done, since a part is 0, is left out.
 * WAITS: no.
 * Entry: the distance's address in bank 7F. Exit: how many places in the cube were filled.
 */
u16 TitleColorCubeMarkSigns(u16 distance)
{
    u16 first = (u16)(rd16(title_color_scratch) + SIGNS_AT);
    u16 turned = first;
    u16 filled = 0;
    u8 signs;

    for (signs = 0; signs < SIGNS; signs++) {
        u16 part;

        for (part = 0; part < PARTS; part++) {
            u8 value = rd8(COLOR_RED + distance + part);

            if ((signs >> part & 1) != 0) {
                value = (u8)-value;
            }
            wr8(COLOR_RED + turned + part, value);
        }
        if (TitleColorIsNew(turned, first) != 0) {
            filled = (u16)(filled + TitleColorCubeMark(turned));
            turned = (u16)(turned + COLOR_BYTES);
        }
    }
    return filled;
}

/*
 * @routine E0:8577 TitleColorCubeMarkOrders
 * WHAT IT DOES: Marks the cube at one distance with its three parts in turn as red, green and blue.
 * HOW: The distance as it is, then turned round by one part, then by two. If the first turn gives the same
 * again, all parts are alike and that is all.
 * WAITS: no.
 * Entry: the distance's address in bank 7F. Exit: how many places in the cube were filled.
 */
u16 TitleColorCubeMarkOrders(u16 distance)
{
    u16 first = (u16)(rd16(title_color_scratch) + ORDERS_AT);
    u16 turned = first;
    u16 filled;

    wr8(COLOR_RED + turned, rd8(COLOR_RED + distance));
    wr16(COLOR_GREEN + turned, rd16(COLOR_GREEN + distance));
    filled = TitleColorCubeMarkSigns(turned);

    turned = (u16)(turned + COLOR_BYTES);
    wr16(COLOR_GREEN + turned, rd16(COLOR_RED + distance));
    wr8(COLOR_RED + turned, rd8(COLOR_BLUE + distance));
    if (TitleColorIsNew(turned, first) == 0) {
        return filled;
    }
    filled = (u16)(filled + TitleColorCubeMarkSigns(turned));

    turned = (u16)(turned + COLOR_BYTES);
    wr16(COLOR_RED + turned, rd16(COLOR_GREEN + distance));
    wr8(COLOR_BLUE + turned, rd8(COLOR_RED + distance));
    return (u16)(filled + TitleColorCubeMarkSigns(turned));
}

/*
 * @routine E0:8607 TitleColorCubeClear
 * WHAT IT DOES: Empties the color cube.
 * HOW: Fills the whole upper half of bank 7F with 0, though the cube has only 4 KB.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleColorCubeClear(void)
{
    TitleMemoryFill(0, PTR(CUBE), CUBE_ROOM);
}

/*
 * @routine E0:8621 TitleColorCubeFill
 * WHAT IT DOES: Fills the color cube around the palette's colors, so that most dots of the scenery find their
 * color by one look.
 * HOW: A table has eight distances, the nearest first, three bytes each; each is copied with the byte after
 * it. It would stop before the last one if 32768 places had been filled, which the cube does not have.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleColorCubeFill(void)
{
    enum { DISTANCES = 8, DISTANCE_BYTES = 3, ENOUGH = 0x8000 };
    u16 distance, filled = 0, from;

    TitleColorCubeClear();
    distance = (u16)(rd16(title_color_scratch) + OFFSET_AT);
    for (from = 0; from < DISTANCES * DISTANCE_BYTES; from += DISTANCE_BYTES) {
        wr16(COLOR_RED + distance, rd16(title_color_distances + from));
        wr16(COLOR_BLUE + distance, rd16(title_color_distances + 2 + from));
        filled = (u16)(filled + TitleColorCubeMarkOrders(distance));
        if (filled >= ENOUGH) {
            return;
        }
    }
}

/*
 * @routine E0:8686 TitleScenerySendColors
 * WHAT IT DOES: Has the scenery's colors sent to the hardware's palette.
 * HOW: Makes them into words, in memory that is given back once they are sent. They go to colors 15 to 246.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: X as the asking for the transfer leaves it.
 */
u16 TitleScenerySendColors(void)
{
    enum { ROOM = 0x0200 };
    u16 words = TitleMemoryTakeFilled(0x0000, ROOM);
    u16 to = words;
    u16 color, transfer;
    int i;

    wr16(title_scenery_color_words, words);
    color = rd16(title_scenery_colors);
    for (i = 0; i < COLORS; i++) {
        wr16(title_record_head + to, TitleColorPack(color));
        to = (u16)(to + 2);
        color = (u16)(color + COLOR_BYTES);
    }

    transfer = TitleTransferTake(TRANSFER_COLORS | GIVE_SOURCE_BACK);
    wr16(TRANSFER_FROM + transfer, rd16(title_scenery_color_words));
    wr16(TRANSFER_BYTES + transfer, COLORS * 2);
    wr8(TRANSFER_TO + transfer, FIRST_COLOR);
    wr8(TRANSFER_BANK + transfer, 0x7F);
    return TitleTransferAsk(transfer).x;
}

/* The square of how far two parts are from each other, by the multiplier. */
static u16 squared_distance(u8 a, u8 b)
{
    u8 distance = a >= b ? (u8)(a - b) : (u8)(b - a);

    wr16(WRMPYA, W(distance, distance));
    return rd16(RDMPYL);
}

/*
 * @routine E0:86F1 TitleColorNearest
 * WHAT IT DOES: Finds the palette's color nearest to a given one and writes its number into the color cube.
 * HOW: Adds up the squares of the three parts' distances, by the multiplier with interrupts off, for all 232
 * colors; the first of equals counts. The nearest distance so far starts at $FF, and a color that no other
 * comes nearer to than that gets number 0. An original bug: only the low byte of that start is set. The high
 * byte is what the stack happens to hold there, so that the limit can also be some 256 times higher; the C
 * takes 0.
 * WAITS: no.
 * Entry: the place in the cube, the color's address in bank 0. Exit: the color's number.
 */
u8 TitleColorNearest(u16 place, u16 color)
{
    u32 wanted = AT(0x00, color);
    u8 red = rd8(wanted);
    u8 green = rd8(wanted + 1);
    u8 blue = rd8(wanted + 2);
    u8 best = PAST_LAST_COLOR, left, number;
    u16 nearest = 0x00FF;
    u16 other = rd16(title_scenery_colors);

    for (left = COLORS; left != 0; left--) {
        u16 sum = squared_distance(rd8(COLOR_RED + other), red);

        sum = (u16)(sum + squared_distance(rd8(COLOR_GREEN + other), green));
        sum = (u16)(sum + squared_distance(rd8(COLOR_BLUE + other), blue));
        if (sum < nearest) {
            nearest = sum;
            best = left;
        }
        other = (u16)(other + COLOR_BYTES);
    }
    number = (u8)(PAST_LAST_COLOR - best);
    wr8(CUBE + place, number);
    return number;
}

/*
 * @routine E0:87C9 TitleColorNumber
 * WHAT IT DOES: Gives the number of the palette's color to be used for a dot.
 * HOW: Looks into the color cube, at the place TitleColorCubePlace works out. Only a place that has no
 * number yet is searched for, and then has one.
 * WAITS: no.
 * Entry: the color's address in bank 0. Exit: the color's number.
 */
u8 TitleColorNumber(u16 color)
{
    u16 place = TitleColorCubePlace(color, 0);
    u8 number = rd8(CUBE + place);

    if (number != 0) {
        return number;
    }
    return TitleColorNearest(place, color);
}
