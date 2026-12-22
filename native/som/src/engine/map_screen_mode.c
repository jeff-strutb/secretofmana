/* The kind of screen a map has, and the heroes' shift in the opening scene. */
#include "engine/map_screen.h"

#include "video/video.h"

/*
 * @routine C1:FD37 PartyShiftLeft
 * WHAT IT DOES: Puts all three heroes 1024 dots further left than the first is, for the opening scene.
 */
void PartyShiftLeft(void)
{
    enum { SHIFT = 1024 };
    s16 across = (s16)(g.actors[0].x - SHIFT);

    for (int hero = 0; hero < HEROES; hero++)
        g.actors[hero].x = across;
}

/*
 * @routine C1:FD52 MapSetScreenMode
 * @routine C1:FD4E MapSetScreenModeFar
 * WHAT IT DOES: Sets the kind of screen: two layers and the text in front, or the ground of a boss's map that turns, at rest.
 * The logo takes the place of the text while it is up.
 */
void MapSetScreenMode(void)
{
    enum { GROUND_TURNS = 0xF8, ONE = 0x100 };

    video_logo((g.map_arrival_kind & ARRIVAL_LOGO) != 0);
    if ((g.map_header_marks & GROUND_TURNS) != GROUND_TURNS) {
        g.map_screen_mode = TWO_LAYERS;
        video_screen(SCREEN_MAP);
        return;
    }
    g.map_screen_mode = TURNING_GROUND;
    video_screen(SCREEN_TURNED_MAP);
    picture.ground.a = ONE;
    picture.ground.b = 0;
    picture.ground.c = 0;
    picture.ground.d = ONE;
}
