/*
 * staff_roll.h: the staff roll: a text of its own kind that runs up the screen, called for by order $7D of a text.
 */
#ifndef SOM_STAFF_ROLL_H
#define SOM_STAFF_ROLL_H

#include "system/flow.h"

/* The order's work for one frame: WAITING as long as it wants to be called again, DONE when the text goes on at
   g.text_pointer, in the next frame. When it is called first, g.text_pointer stands at the $7D itself. The first order after TextRollReset()
   only readies the wandering sprites and their tiles and passes over two bytes, the $7D and the one behind it; the next one
   is the roll, whose text goes up to $7E: $7C and a column, $7D, $7E, $7F, letters. It draws at once through video.h; its
   scroll is g.text_scroll_y, its colours are g.screen_palettes[1] to [3]. */
Progress TextRollFrame(void);
void TextRollReset(void);               /* for TextInit */

#endif
