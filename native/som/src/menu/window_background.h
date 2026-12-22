/* window_background.h: the window's background pattern behind a drawn line of text, and how the wide Japanese letters are
   laid side by side on tiles. */
#ifndef SOM_WINDOW_BACKGROUND_H
#define SOM_WINDOW_BACKGROUND_H

#include "system/types.h"

enum { LINE_COLUMNS = 28 };

/* A drawn line: for each column of tiles the upper and the lower one, eight rows of two planes each. A Japanese piece that
   goes on from a kept edge takes a column more than are shown. */
typedef struct LineTiles {
    u8 tile[LINE_COLUMNS + 1][2][16];
} LineTiles;

const u8 *WindowFindPattern(void);              /* the tiles of the background chosen for the window skin in use */

/* Puts the background behind a line, wherever the line's first plane has no dot. `text` and `filled` may be the same.
   The colours of the messages' window are the caller's. */
void TextFillBackground(const LineTiles *text, LineTiles *filled);

#if JP
/* One letter as it is drawn: 14 dots wide on two columns of tiles, upper and lower tile of each. */
typedef struct KanaTiles {
    u8 tile[2][2][16];
} KanaTiles;

/* Lays the 16 letters of a piece of text side by side, four on seven columns. `shown` letters of the line are there
   already. `edge` is the upper and the lower tile the last piece ended on, NULL for none; it counts only when `shown` is no
   multiple of four, as the piece then goes on inside a tile. */
void TextJoinKana(const KanaTiles letters[16], int shown, const u8 edge[2][16], LineTiles *line);
#endif

#endif
