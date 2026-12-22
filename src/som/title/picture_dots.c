/* The packed picture's dots: a square of blocks read, tinted and turned into the hardware's tiles. */
#include "som.h"

/* Pages of work RAM with a block each: 64 words of light in four of them, the two color differences. */
enum { LIGHT_1 = 0x1600, LIGHT_2 = 0x1700, LIGHT_3 = 0x1800, LIGHT_4 = 0x1900, BLUE = 0x1A00, RED = 0x1B00 };

/* The tints: 64 cells of red, green, blue and a byte unused, 8 a line. Each block of light has a quarter. */
enum { TINTS = 0x1C00, TINT_QUARTER_2 = 0x80, TINT_QUARTER_3 = 0x90, TINT_QUARTER_4 = 0x10 };
enum { CELL = 4, CELL_LINE = 8 * CELL, CELLS_ACROSS = 4, CELLS_DOWN = 4 };

enum { DOTS = 64, SIDE = 8, FULL = 0x3F };

/*
 * @routine E0:9D0E TitleBlockUnpack
 * WHAT IT DOES: Brings one block of the packed picture from its bits to the values of its dots.
 * HOW: Reads the 64 numbers, scales them and transforms them.
 * WAITS: no.
 * Entry: the first number of the block before of the same sort, the direct page for the block. Exit: this
 * block's first number.
 */
u16 TitleBlockUnpack(u16 before, u16 dp)
{
    u16 first = TitleBlockRead_a16(before, rd16(title_picture_reader), dp);

    TitleBlockScale(dp);
    TitleBlockTransform(dp);
    return first;
}

/* Takes the lowest bit off each of eight dots in a row; the first one's comes out highest. */
static u8 take_plane(u16 dots)
{
    u8 plane = 0;
    int i;

    for (i = 0; i < SIDE; i++) {
        u32 dot = title_pointed_bytes + (u16)(dots + i);
        u8 color = rd8(dot);

        wr8(dot, color >> 1);
        plane = (u8)(plane << 1 | (color & 1));
    }
    return plane;
}

/*
 * @routine E0:9D1E TitleTileMake
 * WHAT IT DOES: Turns 64 dots of red, green and blue into a tile of 256 colors and sends it off.
 * HOW: Each dot's color is looked up in the palette, and its number takes the dot's place at the start of
 * the block. Then the tile is made at $C0 behind it: for each pair of bit planes eight lines of two bytes,
 * by shifting the numbers out bit by bit. The caller of the original gets the high byte of the tile's
 * address from the last line's.
 * WAITS: only as the routine that sends the tile does.
 * Entry: the block's address in bank 0. Exit: X as the sending routine leaves it.
 */
u16 TitleTileMake(u16 block)
{
    enum { TILE_AT = 0xC0, PAIRS = 4, PAIR_BYTES = 16 };
    u16 dots = block;
    int i, pair;

    for (i = 0; i < DOTS; i++) {
        u8 color = TitleColorNumber((u16)(block + i * CELL));

        wr8(title_pointed_bytes + (u16)(block + i), color);
    }
    for (i = 0; i < SIDE; i++) {
        u16 tile = (u16)(block + i * 2);

        for (pair = 0; pair < PAIRS; pair++) {
            wr8(title_block_tile + tile, take_plane(dots));
            tile = (u16)(tile + 1);
            wr8(title_block_tile + tile, take_plane(dots));
            tile = (u16)(tile + PAIR_BYTES - 1);
        }
        dots = (u16)(dots + SIDE);
    }
    return TitleSceneryAddTile(W(HI(dots), 0), W(HI(dots), LO(block) + TILE_AT));
}

/*
 * @routine E0:9DB6 TitleSquareUnpack
 * WHAT IT DOES: Unpacks the six blocks of a square of 16 by 16 dots: four of light, one of blue, one of red.
 * HOW: Each block's first number is stored as the difference to the one before of its sort; the last ones
 * are kept for the next square.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSquareUnpack(void)
{
    u16 first = rd16(title_picture_light);

    first = TitleBlockUnpack(first, LIGHT_1);
    first = TitleBlockUnpack(first, LIGHT_2);
    first = TitleBlockUnpack(first, LIGHT_3);
    first = TitleBlockUnpack(first, LIGHT_4);
    wr16(title_picture_light, first);
    first = rd16(title_picture_blue);
    wr16(title_picture_blue, TitleBlockUnpack(first, BLUE));
    first = rd16(title_picture_red);
    wr16(title_picture_red, TitleBlockUnpack(first, RED));
}

/*
 * @routine E0:9DF5 TitleSquareTints
 * WHAT IT DOES: Works out what each of the square's 64 cells adds to red, green and blue.
 * HOW: Red gets half the red difference, blue half the blue one, and green loses a quarter of the red and
 * an eighth of the blue one. All are stored as words over one another, so that of each the low byte stays,
 * and blue's high byte in the fourth place.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSquareTints(void)
{
    u16 i;

    for (i = 0; i < DOTS; i++) {
        u16 half = rd16(title_red_block + i * 2) >> 1;
        u16 quarter = half >> 1;
        u16 eighth;

        wr16(title_tints + i * CELL, half);
        eighth = rd16(title_blue_block + i * 2) >> 3;
        wr16(title_tints + 1 + i * CELL, (u16)-(eighth + quarter));
        wr16(title_tints + 2 + i * CELL, rd16(title_blue_block + i * 2) >> 1);
    }
}

/* Sums of bytes with a sign; `over` tells that the result's sign is wrong. */
static u8 add_signed(u8 a, u8 b, bool *over)
{
    u8 sum = (u8)(a + b);

    *over = (~(a ^ b) & (a ^ sum) & 0x80) != 0;
    return sum;
}

static u8 sub_signed(u8 a, u8 b, bool *over)
{
    u8 rest = (u8)(a - b);

    *over = ((a ^ b) & (a ^ rest) & 0x80) != 0;
    return rest;
}

/* The program's test for a < b with signs. Its compare leaves the overflow of the last sum in place, so it
   goes by that and not by the compare's own. */
static bool is_less(u8 a, u8 b, bool over)
{
    return (((u8)(a - b) & 0x80) != 0) != over;
}

static bool is_more(u8 a, u8 b, bool over)
{
    return a != b && !is_less(a, b, over);
}

/* Makes one dot: light plus tint for blue, green and red, then all three brought back into 0 to 63. */
static void make_dot(u32 dot, u8 light, u16 tints, u8 cell)
{
    bool over = false;
    u8 beyond = 0; /* what stood out most, below 0 or above 63 */
    int part;

    for (part = 2; part >= 0; part--) {
        u8 value = add_signed(rd8(AT(0x00, W(HI(tints), cell + part))), light, &over);

        wr8(dot + (u32)part, value);
        if ((value & 0x80) != 0 && is_less(value, beyond, over)) {
            beyond = value;
        }
        if (is_more(value, FULL, over) && is_more(value, beyond, over)) {
            beyond = value;
        }
    }

    if (beyond == 0) {
        for (part = 2; part >= 0; part--) {
            wr8(dot + (u32)part, rd8(dot + (u32)part) >> 1);
        }
    } else if (!is_less(beyond, FULL, over)) {
        beyond = sub_signed(beyond, FULL, &over);
        for (part = 2; part >= 0; part--) {
            u8 value = rd8(dot + (u32)part);

            if (is_more(value, FULL, over)) {
                value = sub_signed(value, beyond, &over);
            } else {
                value = add_signed(value, beyond, &over);
                if (is_more(value, FULL, over)) {
                    value = FULL;
                }
            }
            wr8(dot + (u32)part, value >> 1);
        }
    } else {
        for (part = 2; part >= 0; part--) {
            u8 value = rd8(dot + (u32)part);

            if (is_less(value, 0, over)) {
                value = sub_signed(value, beyond, &over);
            } else {
                value = add_signed(value, beyond, &over);
                if (is_less(value, 0, over)) {
                    value = 0;
                }
            }
            wr8(dot + (u32)part, value >> 1);
        }
    }
}

/*
 * @routine E0:9E3D TitleBlockColor
 * WHAT IT DOES: Gives a block of light its tints and makes a tile of it.
 * HOW: From the last dot to the first, so that the four bytes a dot takes can grow over the two of its
 * light. The light is a quarter of the word. A cell of tint serves two dots across and two down.
 * What goes above 63 or below 0 is taken off that color and given to the other two, so that the dot keeps
 * its light; the result is halved to 0 to 31. An original bug: the signed compares go by the overflow of
 * the sum before them, not by their own.
 * WAITS: only as the routine that sends the tile does.
 * Entry: the block's address, the address of its quarter of the tints, both in bank 0. Exit: X as the
 * sending routine leaves it.
 */
u16 TitleBlockColor(u16 block, u16 tints)
{
    u8 cell = (u8)(LO(tints) + (CELLS_DOWN - 1) * CELL_LINE + (CELLS_ACROSS - 1) * CELL);
    u32 dot = AT(0x00, block) + (DOTS - 1) * CELL;
    u16 light_at = block;
    int down, twice, across, dots;

    for (down = 0; down < CELLS_DOWN; down++) {
        for (twice = 0; twice < 2; twice++) {
            for (across = 0; across < CELLS_ACROSS; across++) {
                for (dots = 0; dots < 2; dots++) {
                    u16 light = rd16(title_block_last_light + light_at);

                    light_at = (u16)(light_at - 2);
                    make_dot(dot, LO(light >> 2), tints, cell);
                    dot -= CELL;
                }
                cell = (u8)(cell - CELL);
            }
            cell = (u8)(cell + CELLS_ACROSS * CELL);
        }
        cell = (u8)(cell - CELL_LINE);
    }
    return TitleTileMake(block);
}

/*
 * @routine E0:9F74 TitleSquareDraw
 * WHAT IT DOES: Makes the four tiles of an unpacked square.
 * HOW: The tints first, then the blocks of light in their order: top left, bottom left, bottom right, top
 * right.
 * WAITS: only as the routine that sends a tile does.
 * Entry: nothing. Exit: X as the sending routine leaves it.
 */
u16 TitleSquareDraw(void)
{
    TitleSquareTints();
    (void)TitleBlockColor(LIGHT_1, TINTS);
    (void)TitleBlockColor(LIGHT_2, TINTS + TINT_QUARTER_2);
    (void)TitleBlockColor(LIGHT_3, TINTS + TINT_QUARTER_3);
    return TitleBlockColor(LIGHT_4, TINTS + TINT_QUARTER_4);
}
