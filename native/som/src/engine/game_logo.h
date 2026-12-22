/* game_logo.h: the game's logo, which slides in over the opening scene and out again. */
#ifndef SOM_ENGINE_GAME_LOGO_H
#define SOM_ENGINE_GAME_LOGO_H

#include "system/flow.h"

/* A frame's motion of the logo, by g.logo_stage. DONE in the same frame, but for the one in which it stands in full:
   the scene then moves on behind it (MapScrollAtOpening), and the caller waits; and for the last one, which a frame more follows. */
Progress ScreenLogoStep(void);

#endif
