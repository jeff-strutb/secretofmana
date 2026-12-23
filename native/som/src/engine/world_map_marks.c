/* The map of the world: the frame that shows a place on it and the mark of the goal. */
#include "engine/world_maps.h"

#include "data/data.h"
#include "engine/flight_shows.h"
#include "system/state.h"
#include "video/video.h"

/* The frame is four sprites of 16 dots, one corner turned four ways; the goal is a fifth sprite of 8 dots. */
enum { CORNERS = 4, GOAL = 4, CORNER_DOTS = 16 };
enum { FRAME_HIDDEN = 0x10, GOAL_SEEN = 0x08 };         /* bits of the count of frames */
enum { LOOK_CORNER = 0x3FE0, LOOK_EMPTY = 0x3FE1, LOOK_GOAL = 0x3FE2 };

static void hide_frame(void)
{
    for (int i = 0; i < CORNERS; i++)
        g.sprites[i].y = SPRITE_OFF;
}

/* The corners' places are bytes: at the edges of the map the frame comes round. */
static void place_frame(u8 left, u8 top)
{
    for (int i = 0; i < CORNERS; i++) {
        g.sprites[i].x = (u8)(left + (i & 1) * CORNER_DOTS);
        g.sprites[i].y = (u8)(top + (i >> 1) * CORNER_DOTS);
    }
}

/*
 * @routine C2:A801 MapWorldFrameMiddle
 * WHAT IT DOES: Shows the frame in the middle of the screen, hidden for 16 frames of each 32.
 */
void MapWorldFrameMiddle(u16 frames)
{
    if (frames & FRAME_HIDDEN)
        hide_frame();
    else
        place_frame(0x70, 0x60);
    video_sprites(g.sprites);
}

/*
 * @routine C2:A8C8 MapWorldMarksPlace
 * WHAT IT DOES: Puts the frame and the goal where they belong on the screen.
 * HOW: The goal is at a sixteenth of the hovering thing's place in the world, shown only while that is in the sky; the
 * frame at half of its fields. When the scroll goes over the upper edge, the original's next subtraction takes one more.
 */
static void place_marks(int x, int y, int scroll)
{
    enum { GOAL_MIDDLE = 8, FRAME_MIDDLE = 16 };

    if (g.flight_kind & FLIGHT_HOVERING) {
        int line = (g.flight_hover_y >> 4 & 0xFF) - scroll;
        g.sprites[GOAL].x = g.flight_hover_x >> 4 & 0xFF;
        g.sprites[GOAL].y = (u8)(line - GOAL_MIDDLE - (line < 0));
    }

    int top = (y >> 1 & 0xFF) - FRAME_MIDDLE;
    place_frame((u8)((x >> 1) - FRAME_MIDDLE), (u8)(top - scroll - (top < 0)));
}

/*
 * @routine C2:A852 MapWorldMarksShow
 * WHAT IT DOES: Shows the frame at its place on the map of the world, and the goal.
 * HOW: The goal's tile changes every 8 frames with an empty one; the frame is hidden for 16 frames of each 32, and the
 * goal then stays where it was.
 */
void MapWorldMarksShow(u16 frames, int x, int y, int scroll)
{
    g.sprites[GOAL].look = frames & GOAL_SEEN ? LOOK_GOAL : LOOK_EMPTY;
    if (frames & FRAME_HIDDEN)
        hide_frame();
    else
        place_marks(x, y, scroll);
    video_sprites(g.sprites);
}

/*
 * @routine C2:AE55 MapWorldMarksSprites
 * WHAT IT DOES: Hides all sprites and gives the four corners of the frame their tile.
 */
static void set_up_sprites(void)
{
    enum { TURNED_ACROSS = 0x4000, TURNED_DOWN = 0x8000 };

    for (int i = 0; i < SPRITES; i++) {
        g.sprites[i].x = 255;
        g.sprites[i].y = SPRITE_OFF;
        g.sprites[i].large = i < CORNERS;
        g.sprites[i].from = SPRITE_COMMON;
    }
    for (int i = 0; i < CORNERS; i++)
        g.sprites[i].look = (u16)(LOOK_CORNER | (i & 1 ? TURNED_ACROSS : 0) | (i & 2 ? TURNED_DOWN : 0));
}

/*
 * @routine C2:ADEE MapWorldMarksSetUp
 * @routine C2:AE1D MapWorldMarkTile
 * @routine C2:AE39 MapWorldMarkTileSecond
 * @routine C2:AEA5 MapWorldSpritesSend
 * WHAT IT DOES: Puts the pictures, the sprites and the colours of the marks on the screen.
 */
void MapWorldMarksSetUp(void)
{
    enum { FIRST_TILE = 0x1E0, ROW_BELOW = 0x1F0, TILE_BYTES = 32, COLOUR = 0xF1 };
    static const u16 white_and_red[2] = { 0x7FFF, 0x001F };

    video_tiles(TILES_SPRITES, FIRST_TILE, data_at(SET_WORLD_MARKS, 0), 3);
    video_tiles(TILES_SPRITES, ROW_BELOW, data_at(SET_WORLD_MARKS, 3 * TILE_BYTES), 2);
    video_colours(COLOUR, 2, white_and_red);
    set_up_sprites();
    video_sprites(g.sprites);
}
