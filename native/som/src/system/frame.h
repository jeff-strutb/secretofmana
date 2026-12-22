/*
 * frame.h: what one update of system/main.c does, and how a frame ends.
 *
 *   1. the controls are read (input/controls.h);
 *   2. the current part of the game (flow.h) has its turn, unless flow_hold() keeps it from running. One that ends or
 *      leaves gives way to the next, which has its first turn in the same update;
 *   3. the frame ends, held or not:
 *        while EffectBlankTaken()     EffectBlankHandler(), and nothing is counted;
 *        FRAME_END_MAP                with WANT_FRAME in g.blank_wanted g.frame_counter goes on; then ScreenVerticalBlank();
 *        FRAME_END_GLOBE              g.frame_counter goes on;
 *        FRAME_END_FLAT_MAP           its low byte alone goes on, and never carries into the high one, as in the original;
 *        FRAME_END_NONE               nothing: who has the screen does all by himself.
 *
 * L, R, Start and Select held together start the game again: ScreenReadPads() (engine/pads.h) sees it, so only where the game
 * reads its pads.
 *
 * So a routine that waits on a map sets its WANT_ bit and returns WAITING, and does not count. FlightRun counts for itself.
 */
#ifndef SOM_SYSTEM_FRAME_H
#define SOM_SYSTEM_FRAME_H

typedef enum FrameEnd { FRAME_END_NONE, FRAME_END_MAP, FRAME_END_GLOBE, FRAME_END_FLAT_MAP } FrameEnd;

/* How frames end from this one on; hands back how they did, for whoever takes the screen only for a while and puts it back.
   Every part begins with FRAME_END_NONE, which is right for the title, the menu behind it and the flight; MapRun sets
   FRAME_END_MAP. Over these: the globe and the flat map set theirs, the big menus (MenuRun) and the creature's show
   FRAME_END_NONE. */
FrameEnd frame_end_set(FrameEnd end);

#endif
