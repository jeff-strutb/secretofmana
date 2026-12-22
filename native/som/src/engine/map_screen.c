/* Entering a map: how its layers are laid over each other, and the way back out of a dungeon. */
#include "engine/map_screen.h"

#include "data/data.h"
#include "engine/vertical_blank.h"
#include "video/video.h"

/* What a map shows, from what is kept of its setting. */
void MapScreenShow(void)
{
    enum { MOSAIC_LAYERS = 0x0F, SIZE_AT = 4 };

    video_lines_clear_all();
    ScreenShadingOff();
    video_plain();
    picture.mosaic = (u8)((g.map_mosaic >> SIZE_AT) + 1);
    picture.mosaic_layers = g.map_mosaic & MOSAIC_LAYERS;
    picture.main = g.map_main_screens;
    picture.sub = g.map_sub_screens;
    video_sums(g.map_colour_sums);
}

/*
 * @routine C2:AA60 MapScreenSetUp
 * @routine C2:AA5C MapScreenSetUpFar
 * WHAT IT DOES: Sets which layers a map shows, which are mixed, and the colour behind them.
 * HOW: Nine bytes for each setting: the mosaic, the main screen, the sub screen, how colours are added, three that nothing
 * reads, and the first colour of the palette.
 */
void MapScreenSetUp(void)
{
    enum { NUMBER = 0x3F, ENTRY = 9, MOSAIC = 0, MAIN, SUB, SUMS, BACK_COLOUR = 7 };
    const u8 *setting = &data.map_screen_settings[(g.map_screen_setting & NUMBER) * ENTRY];

    g.map_mosaic = setting[MOSAIC];
    g.map_main_screens = setting[MAIN];
    g.map_sub_screens = setting[SUB];
    g.map_colour_sums = setting[SUMS];
    g.map_back_colour = data_u16(&setting[BACK_COLOUR]);
    g.screen_palettes[0] = g.map_back_colour;
    g.map_colours[0] = g.map_back_colour;
    MapScreenShow();
}

/*
 * @routine C2:AB03 MapNoteWayBack
 * WHAT IT DOES: Takes the byte that says what kind of place a map is, and on entering a dungeon notes the door, so that one
 * can come back to it.
 */
void MapNoteWayBack(u8 place)
{
    enum { LAYER_MOVEMENT = 0x1F, INSIDE = 0x20, ALL_AS_NOTED = 0x83 };
    u8 before = g.place_now;

    g.layer_movement = place & LAYER_MOVEMENT;
    if (g.map_arrival_kind == ALL_AS_NOTED)
        return;
    g.place_now = place;
    if ((place & INSIDE) && !(before & INSIDE))
        g.door_kept = g.door_number;
    else if (!(place & INSIDE) && (before & INSIDE))
        g.door_kept = 0;
}
