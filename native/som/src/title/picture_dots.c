/* The packed picture's dots: squares of 16 by 16 dots are unpacked, tinted, and handed on as four tiles each. */
#include "title/picture.h"
#include "title/picture_blocks.h"
#include "title/scenery.h"

enum { SIDE = 8, FULL = 63 };
enum { RED, GREEN, BLUE, PARTS };

/* A square: four blocks of light, and a cell of tint for every four dots. */
typedef struct Square {
    s16 light[4][BLOCK_DOTS];               /* top left, bottom left, bottom right, top right */
    s16 blue[BLOCK_DOTS], red[BLOCK_DOTS];  /* the colour differences */
} Square;

/* The first number of the last block of each sort. */
typedef struct LastBlocks { int light, blue, red; } LastBlocks;

/*
 * @routine E0:9DB6 TitleSquareUnpack
 */
static void TitleSquareUnpack(Square *square, LastBlocks *last, TitleBits *reader)
{
    for (int i = 0; i < 4; i++)
        last->light = TitleBlockUnpack(square->light[i], last->light, reader);
    last->blue = TitleBlockUnpack(square->blue, last->blue, reader);
    last->red = TitleBlockUnpack(square->red, last->red, reader);
}

/*
 * @routine E0:9DF5 TitleSquareTints
 * WHAT IT DOES: Works out what each of the square's 64 cells adds to red, green and blue.
 * HOW: Red gets half the red difference, blue half the blue one, green loses a quarter of the red and an eighth of the
 * blue one. Of each only eight bits are kept.
 */
static void TitleSquareTints(s8 tints[BLOCK_DOTS][PARTS], const Square *square)
{
    for (int i = 0; i < BLOCK_DOTS; i++) {
        tints[i][RED] = (s8)(square->red[i] >> 1);
        tints[i][GREEN] = (s8)-((square->blue[i] >> 3) + (square->red[i] >> 2));
        tints[i][BLUE] = (s8)(square->blue[i] >> 1);
    }
}

/* A sum in eight bits. `spilled` is set to whether it did not fit, so that its sign is wrong. */
static s8 eight_bits(int sum, bool *spilled)
{
    *spilled = sum < -128 || sum > 127;
    return (s8)sum;
}

/*
 * Whether a is below b, as the original finds it. It makes a mistake: a difference of eight bits has the wrong sign when
 * it did not fit, and for that it looks at the sum made before and not at the difference itself. So after a sum that
 * spilled the answer is turned round, and a difference that spills is not noticed.
 */
static bool is_below(s8 a, s8 b, bool spilled)
{
    return ((s8)(a - b) < 0) != spilled;
}

static bool is_above(s8 a, s8 b, bool spilled)
{
    return a != b && !is_below(a, b, spilled);
}

/*
 * Makes one dot: light plus tint for each part, all three then brought back into 0 to 63 and halved. What goes beyond is
 * taken off the part that stands out and given to the others, so that the dot keeps its light.
 */
static void make_dot(u8 dot[PARTS], s8 light, const s8 tint[PARTS])
{
    s8 value[PARTS];
    s8 beyond = 0;              /* what stands out most, below 0 or above 63 */
    bool spilled = false;

    for (int part = BLUE; part >= RED; part--) {
        s8 sum = eight_bits(tint[part] + light, &spilled);

        value[part] = sum;
        if (sum < 0 && is_below(sum, beyond, spilled))
            beyond = sum;
        if (is_above(sum, FULL, spilled) && is_above(sum, beyond, spilled))
            beyond = sum;
    }

    if (beyond != 0 && !is_below(beyond, FULL, spilled)) {
        beyond = eight_bits(beyond - FULL, &spilled);
        for (int part = BLUE; part >= RED; part--) {
            if (is_above(value[part], FULL, spilled)) {
                value[part] = eight_bits(value[part] - beyond, &spilled);
            } else {
                value[part] = eight_bits(value[part] + beyond, &spilled);
                if (is_above(value[part], FULL, spilled))
                    value[part] = FULL;
            }
        }
    } else if (beyond != 0) {
        for (int part = BLUE; part >= RED; part--) {
            if (is_below(value[part], 0, spilled)) {
                value[part] = eight_bits(value[part] - beyond, &spilled);
            } else {
                value[part] = eight_bits(value[part] + beyond, &spilled);
                if (is_below(value[part], 0, spilled))
                    value[part] = 0;
            }
        }
    }
    for (int part = RED; part < PARTS; part++)
        dot[part] = (u8)value[part] >> 1;
}

/*
 * @routine E0:9E3D TitleBlockColor
 * @routine E0:9D1E TitleTileMake
 * WHAT IT DOES: Gives a block of light its tints and makes a tile of it. The light is a quarter of the block's number.
 * `first_cell` is the first cell of the block's quarter of the tints; a cell serves two dots across and two down.
 */
static void TitleBlockColor(const s16 light[BLOCK_DOTS], const s8 tints[BLOCK_DOTS][PARTS], int first_cell)
{
    u8 dots[BLOCK_DOTS];

    for (int y = 0; y < SIDE; y++) {
        for (int x = 0; x < SIDE; x++) {
            u8 dot[PARTS];

            make_dot(dot, (s8)(light[y * SIDE + x] >> 2), tints[first_cell + y / 2 * SIDE + x / 2]);
            dots[y * SIDE + x] = TitleColorNumber(dot[RED], dot[GREEN], dot[BLUE]);
        }
    }
    TitleSceneryAddTile(dots);
}

/*
 * @routine E0:9F74 TitleSquareDraw
 */
static void TitleSquareDraw(const Square *square)
{
    static const u8 first_cell[4] = { 0, 4 * SIDE, 4 * SIDE + 4, 4 };
    s8 tints[BLOCK_DOTS][PARTS];

    TitleSquareTints(tints, square);
    for (int i = 0; i < 4; i++)
        TitleBlockColor(square->light[i], tints, first_cell[i]);
}

/*
 * @routine E0:A009 TitlePictureUnpack
 */
void TitlePictureUnpack(TitleBits *reader, int first_light)
{
    LastBlocks last = { .light = first_light };
    Square square;

    for (int i = 0; i < PICTURE_SQUARES_DOWN * PICTURE_SQUARES_ACROSS; i++) {
        TitleSquareUnpack(&square, &last, reader);
        TitleSquareDraw(&square);
    }
}
