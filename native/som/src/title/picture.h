/* picture.h: the packed picture behind the prologue: its codes, and the dots made from them. */
#ifndef SOM_TITLE_PICTURE_H
#define SOM_TITLE_PICTURE_H

#include "data/data.h"
#include "system/types.h"

/* The picture in 8 by 8 tiles: squares of 2 by 2, from left to right, the lines of squares from the bottom up; in a square
   the tiles come top left, bottom left, bottom right, top right as the picture stands on the screen's map. */
enum { PICTURE_SQUARES_ACROSS = 16, PICTURE_SQUARES_DOWN_MOST = 13 };
#define PICTURE_SQUARES_DOWN (data_full_title() ? PICTURE_SQUARES_DOWN_MOST : 12)

/* A reader of the packed numbers, with the tree of their codes. */
typedef struct TitleBits {
    struct { u16 to[2]; } fork[255];    /* the next fork, or TITLE_BITS_VALUE and a value */
    const u8 *from;
    u16 bits;                   /* those at hand, the next one highest */
    u8 left;                    /* how many */
    u8 zeros;                   /* still to come of a run */
} TitleBits;
enum { TITLE_BITS_VALUE = 0x100 };

/* Makes the tree from the table at the start of the packed data and sets the reader behind it. Gives the picture's first
   light, which TitlePictureUnpack wants. */
int TitleBitsOpen(TitleBits *reader, const u8 *packed);
int TitleBitsReadNumber(TitleBits *reader);             /* -64 to 63 */

/* Unpacks the whole picture, after its colours have been read with the same reader and the colour cube is filled. Hands
   each tile to TitleSceneryAddTile. */
void TitlePictureUnpack(TitleBits *reader, int first_light);

#endif
