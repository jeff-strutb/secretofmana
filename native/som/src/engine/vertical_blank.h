/* vertical_blank.h: the end of a frame on a map: what the frame has changed is shown. */
#ifndef SOM_VERTICAL_BLANK_H
#define SOM_VERTICAL_BLANK_H

#include "system/state.h"

/* The end of each frame of a map, after everything else in it. What g.blank_wanted asks for is shown and the marks are
   cleared: with a frame ready the colours, g.sprites, the edges of the map, the status line, the pictures of the objects whose
   turn it is and the scrolls; without one only the colours or the sprites when these are asked for. The text's window is
   served every time (TextFrameEnd, and the shading of its lines). Whether a frame is ready says also whether g.frame_counter
   goes on: main.c counts it before the call. */
void ScreenVerticalBlank(void);

/* The objects and the scrolls once more, for the same frame seen from another place. */
void ScreenShowView(void);

/* The shading of the text's window begins anew, if one is open: for whoever clears what changes from line to line. */
void ScreenShadingOff(void);

#endif
