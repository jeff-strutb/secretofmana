/* health_frames.c: the frames of the status line at the foot of the screen, one for each hero in play. */
#include "engine/health_frames.h"

#include "engine/objects.h"
#include "engine/party_health.h"
#include "engine/party_icons.h"
#include "video/video.h"

enum { FRAME_COLUMNS = 10, FRAME_LINES = 3, FRAME_LINE = 25 };

/*
 * @routine C1:E228 ScreenHealthDrawFrame
 * WHAT IT DOES: Draws the frame of one hero in the status line, with the number of the player who leads him.
 * HOW: The cells of the gauge get the hero's own colours, but in maps with another kind of text window all have the same.
 */
static void ScreenHealthDrawFrame(const Actor *hero, int column)
{
    enum { NOBODY = 0x16, FIRST_PLAYER = 0x21, FIRST_COLOURS = 0x24, GAUGE_AT = 4, GAUGE_CELLS = 5 };
    u8 mark = hero->player != 0 ? FIRST_PLAYER + hero->player - 1 : NOBODY;
    u8 look = FIRST_COLOURS;
    u16 cells[FRAME_LINES * FRAME_COLUMNS];

    for (int i = 0; i < COUNT(cells); i++)
        cells[i] = data.status_frame_tiles[i];
    if (!(g.map_header_marks & MAP_TEXT_KIND))
        look += actor_number(hero) * 4;

    video_map(MAP_TEXT, column, FRAME_LINE, FRAME_COLUMNS, FRAME_LINES, cells);
    video_map_tiles(MAP_TEXT, column + 1, FRAME_LINE, 1, 1, &mark);
    video_map_look(MAP_TEXT, column + GAUGE_AT, FRAME_LINE + 1, GAUGE_CELLS, 1, look);
}

/*
 * @routine C1:E113 ScreenHealthDrawFrames
 * WHAT IT DOES: Draws the frames of the status line for the heroes in play, in the middle of the line. None before the story has begun.
 * HOW: A frame is ten columns wide, so the first one starts five columns more to the left for each hero more.
 */
static void ScreenHealthDrawFrames(void)
{
    enum { GAUGE = 0x4D, FRAME = 11 };  /* where one hero alone has them */
    const Actor *shown[HEROES];
    int count = 0;

    if (g.event_flags[0] == 0)
        return;
    for (int i = 0; i < HEROES; i++)
        if (actor_in_play(&g.actors[i]))
            shown[count++] = &g.actors[i];

    int left = (count - 1) * (FRAME_COLUMNS / 2);
    for (int i = 0; i < count; i++) {
        g.gauges[actor_number(shown[i])].column = (u8)(GAUGE - left + i * FRAME_COLUMNS);
        ScreenHealthDrawFrame(shown[i], FRAME - left + i * FRAME_COLUMNS);
    }
}

/*
 * @routine C1:E104 ScreenHealthRebuild
 * @routine C1:E0D7 ScreenHealthRebuildFar
 * @routine C1:E0DB ScreenHealthRebuildShown
 * WHAT IT DOES: Builds the status line anew.
 */
void ScreenHealthRebuild(void)
{
    ScreenHealthResetGauges();
    ScreenHealthClearLine();
    ScreenHealthDrawFrames();
    ScreenHealthWrite();
    ScreenIconsSend();
}
