/*
 * painting.h: the painting that the title has in place of the cartridge's picture of 256 dots. It is in the program itself
 * (cmake/pictures.cmake), is made as large as the window asks for and fills it: a window of another shape than its own shows less of it, at the
 * sides or above and below.
 */
#ifndef SOM_PAINTING_H
#define SOM_PAINTING_H

#include "nshvc/nshvc.h"
#include "system/types.h"

bool painting_is_there(void);           /* the program was built with one */

/* From the game's draw: makes it anew if the window has another size, which takes as long as a few pictures. */
void painting_prepare(void);
/* The same: the list that shows it, for picture.painting (video.h). */
nshvc_draw_list painting_lay(s32 open, s32 up);

#endif
