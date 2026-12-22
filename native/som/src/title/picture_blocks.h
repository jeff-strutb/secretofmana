/* picture_blocks.h: a block of the packed picture, for picture_dots.c. */
#ifndef SOM_TITLE_PICTURE_BLOCKS_H
#define SOM_TITLE_PICTURE_BLOCKS_H

#include "title/picture.h"

enum { BLOCK_DOTS = 64 };       /* 8 lines of 8 */

/* Brings the next block from its packed bits to the values of its dots. `before` is the first number of the block before
   of the same sort; gives this block's. */
int TitleBlockUnpack(s16 block[BLOCK_DOTS], int before, TitleBits *reader);

#endif
