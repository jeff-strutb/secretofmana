/* The map's screen made ready for a menu, and put back after one. */
#include "engine/map_screen.h"

#include "actor/actor.h"
#include "engine/health_frames.h"
#include "engine/map_picture.h"
#include "engine/map_setup.h"
#include "engine/menu_call.h"
#include "engine/object_draw.h"
#include "engine/screen_colours.h"
#include "engine/screen_fades.h"
#include "video/video.h"

/*
 * @routine C1:F3EA ScreenAfterRing
 * WHAT IT DOES: Puts the sprites and their colours back in order after a ring menu that an event opened.
 */
void ScreenAfterRing(void)
{
    SpriteTableClear();
    ScreenSpriteColoursBack();
}

/*
 * @routine C1:F3F3 ScreenBeforeRing
 * WHAT IT DOES: Makes the screen ready for a ring menu that an event opens.
 */
void ScreenBeforeRing(void)
{
    ObjectDrawForMenu();
    ScreenKeepColours();
}

/*
 * @routine C1:FF6B ScreenRestoreMap
 * WHAT IT DOES: Sets the screen for the map again and brings its tiles, colours and status line, and a boss's pictures.
 * HOW: The first layer stands within its first 256 dots each way until the next frame sets the scrolls.
 */
static void restore_map(void)
{
    enum { MENU_MARKS = 0x0F };

    MapScreenShow();
    g.flight_kind &= (u8)~MENU_MARKS;
    g.map_arrival_kind = 0;
    MapSetScreenMode();
    picture.scroll[0].x = (u8)g.layer_1_shown_x;
    picture.scroll[0].y = (u8)g.layer_1_shown_y;
    MapLoadPictures();
    MapPictureDraw();
    ScreenHealthRebuild();
    if (g.boss_in_play)
        ActorReloadBigEnemy();
    g.screen_palettes[0] = g.map_back_colour;
    g.map_colours[0] = g.map_back_colour;
}

/*
 * @routine C1:FF3A ScreenAfterMenu
 * WHAT IT DOES: Brings the map's picture back after a menu that had the whole screen, and fades it in, a step each frame.
 */
void ScreenAfterMenu(void)
{
    enum { DARK = 0, FULL = 15, EACH_FRAME = 1 };

    picture.dark = true;
    restore_map();
    ScreenFadeFromTo(DARK, FULL, EACH_FRAME, EACH_FRAME);
}
