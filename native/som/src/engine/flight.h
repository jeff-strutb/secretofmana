/*
 * flight.h: the flight on the creature, as the other parts see it: how it begins, moves, is seen and ends.
 *
 * FlightRun is a part of the game (flow.h). It ends with flow_leave_for(MapRun): over good ground, in the hovering thing, or
 * when a flight that goes by itself is over (FlightLandByItself). It counts g.frame_counter itself, once a pass and
 * after everything else, as its own vertical blank did; the two dark frames it begins with are not counted.
 * What only the flight's own files share is in flight_parts.h.
 */
#ifndef SOM_FLIGHT_H
#define SOM_FLIGHT_H

#include "system/flow.h"
#include "system/state.h"

/* ---- the whole of it: flight_run.c, flight_begin.c ---- */
void FlightFirstValues(void);           /* a game begins: where in the world the first flight starts, and what the engine keeps between maps is emptied */
/* Takes off from a map: MapRunFrame calls it and returns. Sets how high the flight begins and that it spins up, or,
   by_itself, that a flight without the player follows (bit 0 of g.leave_state). */
void FlightStartFromMap(bool by_itself);
Progress FlightRun(void);
void FlightFollowView(void);            /* the view has another shape and no pass follows: lays the picture shown last out for it */

/* ---- moving over the world: flight_steer.c ---- */
/* How far the flight goes in a frame, in dots; negative to the left and up. */
typedef struct FlightStep { s16 x, y; } FlightStep;

void FlightClear(void);                 /* the steering, the creature and all else in flight_parts.h at their start: for a flight and for the globe */
void FlightTurnByPad(void);             /* left and right turn g.flight_heading and the horizon, and the turn runs out */
/* The step backwards along the heading at a speed: `slowness` divides g.flight_sine and g.flight_cosine, 11 for the
   globe. What is left over goes into the next call. */
FlightStep FlightSplitSpeed(u8 slowness);
void FlightMoveBackwards(FlightStep step);      /* adds the step to g.world_x and g.world_y, and notes the row and column of ground that are wanted */
void FlightDarkenView(void);            /* begins the change between the slanted view and the one from above */

/* ---- flights that go by themselves: flight_goal.c, flight_landing.c ---- */
/* The heading to a goal `across` and `down` away, sizes without sign, that lies in the quarter 0 to 3 of the circle. */
u16 FlightHeadToGoal(u16 across, u16 down, int quarter);
/* Lets one more dot of g.flight_ground_shown come out of the mist, scattered over the 1024: g.flight_show.uncovered_at goes on. */
void FlightUncoverByte(void);
void FlightLandByItself(void);          /* the heroes come down on the map below: the flight is over, return at once */

/* ---- pictures and colours, for FlightLoadPictures ---- */
void FlightHoverLoad(void);             /* flight_hover.c: tiles and colours of the thing that hovers in the sky */
void FlightLoadHeroes(void);            /* flight_heroes.c: the heroes who tumble through the air, for the flight without the creature */
void FlightLoadHeroColours(void);       /* their colours, into g.sprite_palettes */

#endif
