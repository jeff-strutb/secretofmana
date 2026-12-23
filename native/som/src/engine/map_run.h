/*
 * map_run.h: the map as a part of the game (flow.h).
 *
 * MapRun loads the map g.map_number and runs it, frame after frame, until something else is begun with
 * flow_leave_for(). Inside a frame a menu, a ring or an event's show can have the screen for as long as it likes: the
 * routine that opened it returns WAITING, and the rest of that frame is done when it is over. So in such frames nothing of
 * the map has a turn, no pads are read for it, and g.frame_turn stands still.
 *
 * An event's turn is over as EventTurn (engine/events.h) says: with EVENT_HAS_SCREEN MapRunFrame returns WAITING and begins the
 * next frame with EventRun again; with EVENT_LEFT_MAP MapRun is DONE. At the end of a whole frame it asks for WANT_FRAME.
 * How the frame ends and what counts g.frame_counter is in system/frame.h.
 */
#ifndef SOM_ENGINE_MAP_RUN_H
#define SOM_ENGINE_MAP_RUN_H

#include "system/flow.h"

Progress MapRun(void);
bool MapFrameIsOver(void);              /* a whole frame was done last: nothing waits in the middle of one */

/* boot_game.c */
/* Begins to play, in a new game or a loaded one: `map` is the number of the door it is entered by. It is
   flow_leave_for(MapRun): return at once. */
void BootEnterGame(int map);
void ScreenSwitchOff(void);                     /* nothing is shown: dark, no line effects, no windows. For a new kind of screen */

#endif
