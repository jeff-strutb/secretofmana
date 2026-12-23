/* The end of a frame on a map: what is shown of it. */
#include "engine/vertical_blank.h"

#include "actor/actor_drawing.h"
#include "engine/map_screen.h"
#include "engine/map_view.h"
#include "engine/object_tile_sending.h"
#include "engine/screen_colours.h"
#include "menu/text.h"
#include "plus/plus.h"
#include "plus/status_line.h"
#include "video/video.h"

enum { ROW_COLOURS = 15 };      /* the colours of a palette without its first */

static KEEP bool shading_on;

/* Takes the shading of the text's window off the lines; its colours come with the next picture. */
void ScreenShadingOff(void)
{
    shading_on = false;
    video_line_colours_clear();
}

/*
 * @routine C0:C42C ScreenRestoreTextColours
 * WHAT IT DOES: Puts back the first seven colours after a text window has shaded them.
 */
static void restore_text_colours(void)
{
    enum { SHADED = 7 };

    for (int i = 1; i <= SHADED; i++)
        g.screen_palettes[i] = g.map_colours[i];
}

/*
 * @routine C0:C1E7 ScreenServeText
 * WHAT IT DOES: Shades the lines of the text's window: down 15 lines the text's colours become those of the map's first
 * palette, one more on each line. The map behind door 0 has none.
 */
static void shade_window(void)
{
    enum { FIRST_LINE = 159 };

    if (!g.text_status.window_open || (!shading_on && g.door_number == 0))
        return;
    shading_on = true;
    for (int i = 0; i < ROW_COLOURS; i++)
        video_line_colour(FIRST_LINE + i, 1 + i, g.map_colours[1 + i]);
}

static void show_colours(void)
{
    video_shadow_colour(ScreenShadowColour());
    if (g.colour_shift.on) {
        video_colours(0, COUNT(g.moved_palettes), g.moved_palettes);
        return;
    }
    video_colours(0, COUNT(g.screen_palettes), g.screen_palettes);
    video_colours(COUNT(g.screen_palettes), COUNT(g.sprite_palettes), g.sprite_palettes);
}

/* A boss that is drawn as the second layer. The original puts it aside when the most of it is off its screen; a larger view shows it on. */
static void show_boss_layer(void)
{
    s16 x, y;

    picture.second_alone = g.boss_in_play && g.layer_2_scrolls == 0;
    if (picture.second_alone && view_is_larger() && ActorLayerPlace(&x, &y)) {
        picture.scroll[1].x = x;
        picture.scroll[1].y = y;
    }
}

/*
 * @routine C0:C170 ScreenSetScroll
 * WHAT IT DOES: Sets the scrolling of the three layers, and of the ground of a boss's map, which goes with the first.
 * HOW: The shaking turns one bit of a scroll round: that of two dots. A second layer is shaken only if it scrolls. The
 * second and the third layer are never further down than 255.
 */
static void set_scroll(void)
{
    int shake_x = 0;
    int shake_y = 0;

    picture.scroll[0].x = (s16)(g.layer_1_shown_x ^ (g.map_shake_x & 2));
    picture.scroll[0].y = (s16)(g.layer_1_shown_y ^ (g.map_shake_y & 2));
    picture.ground.x = picture.scroll[0].x;
    picture.ground.y = picture.scroll[0].y;

    if (g.layer_2_scrolls != 0) {
        shake_x = (g.map_shake_x & 4) >> 1;
        shake_y = (g.map_shake_y & 4) >> 1;
    }
    picture.scroll[1].x = (s16)(g.layer_2_shown_x ^ shake_x);
    picture.scroll[1].y = (u8)(g.layer_2_shown_y ^ shake_y);

    show_boss_layer();
    MapViewFollow();

    picture.scroll[2].x = (s16)g.text_scroll_x;
    picture.scroll[2].y = (u8)g.text_scroll_y;
}

void ScreenShowView(void)
{
    video_sprites(g.sprites);
    set_scroll();
}

/* A hero's part of the status line that changes: the levels and the gauge, before his hit points. */
static void show_gauge(const HeroGauge *gauge)
{
    enum { ROW = 24, WIDTH = 32, LEVELS = 2 };
    u8 tiles[LEVELS + COUNT(gauge->tiles)] = { gauge->level_tile, gauge->skill_tile };

    if (gauge->column == 0)
        return;
    for (int i = 0; i < COUNT(gauge->tiles); i++)
        tiles[LEVELS + i] = gauge->tiles[i];
    for (int i = 0; i < COUNT(tiles); i++) {
        int column = gauge->column + i;

        video_map_tiles(MAP_TEXT, column % WIDTH, ROW + column / WIDTH, 1, 1, &tiles[i]);
    }
}

/*
 * @routine C0:C238 ScreenSendMapParts
 * @routine C0:C0A8 ScreenVerticalBlank
 * WHAT IT DOES: Brings the picture of a map up to date at the end of a frame.
 * HOW: The colours are shown when a frame is ready, when they are asked for, or always while a text window shades the lines.
 * When the shading has just ended, the first seven are put back before.
 */
void ScreenVerticalBlank(void)
{
    bool colours = g.text_status.window_open || (g.blank_wanted & (WANT_FRAME | WANT_COLOURS));

    if (g.map_screen_mode == TURNING_GROUND) {
        picture.mode = TURNING_GROUND;
        picture.main = g.map_main_screens;
    }
    if (shading_on && !g.text_status.window_open && g.door_number != 0) {
        ScreenShadingOff();
        restore_text_colours();
        colours = true;
    }
    if (colours)
        show_colours();
    if (g.blank_wanted & (WANT_FRAME | WANT_SPRITES))
        video_sprites(g.sprites);
    if (g.blank_wanted & WANT_FRAME) {
        if (plus_game())
            plus_status_draw();
        for (int hero = 0; hero < HEROES && !plus_game(); hero++)
            show_gauge(&g.gauges[hero]);
        ScreenSendObjectTiles();
        set_scroll();
    }
    TextFrameEnd();
    shade_window();
    picture.brightness = g.screen_brightness;
    picture.dark = false;
    g.blank_wanted = 0;
}
