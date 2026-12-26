/* Going into the game, and a screen with nothing on it. */
#include "engine/events.h"
#include "engine/flight.h"
#include "engine/map_run.h"
#include "engine/map_view.h"
#include "system/state.h"
#include "video/video.h"

/*
 * @routine C0:800C BootEnterGame
 * WHAT IT DOES: Begins to play, in a new game or a loaded one, on a given map.
 * HOW: The map is entered by the event for its door. The heroes come in facing down.
 */
void BootEnterGame(int map)
{
    enum { FACING_DOWN_THERE = 1 };

    video_init();
    MapViewEmptied();
    FlightFirstValues();
    EventStart((u16)(map | EVENT_DOORS));
    g.leave_state = 0;
    g.leave_way = LEAVE_BY_FADE;
    g.arrive_facing = FACING_DOWN_THERE;
    flow_leave_for(MapRun);
}

/*
 * @routine C0:87C4 ScreenSwitchOff
 * WHAT IT DOES: Makes the screen dark and stops what changes from line to line, and the windows.
 */
void ScreenSwitchOff(void)
{
    picture.dark = true;
    video_lines_clear_all();
    video_line_colours_clear();
    for (int i = 0; i < COUNT(picture.window_use); i++)
        picture.window_use[i] = (WindowUse){ 0 };
}
