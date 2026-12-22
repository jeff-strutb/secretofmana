/* flight_shows.h: the flights that go by themselves, and what kinds of flight there are. */
#ifndef SOM_ENGINE_FLIGHT_SHOWS_H
#define SOM_ENGINE_FLIGHT_SHOWS_H

#include "system/types.h"

/* g.flight_kind. The low four bits count only while a flight goes by itself; with none of them the heroes fly without
   the creature. */
enum {
    FLIGHT_TO_GOAL = 0x01,
    FLIGHT_CIRCLES_FIRST = 0x02,        /* in circles; FLIGHT_LAND_UP follows it */
    FLIGHT_CIRCLES_SECOND = 0x04,       /* in circles, darker; FLIGHT_HOVERING follows it */
    FLIGHT_CIRCLES = FLIGHT_CIRCLES_FIRST | FLIGHT_CIRCLES_SECOND,
    FLIGHT_WITH_CREATURE = 0x0F,        /* any of these: the creature carries the heroes */
    FLIGHT_HOVERING = 0x40,             /* the hovering thing is in the sky; other colours */
    FLIGHT_LAND_UP = 0x80               /* the sunken land is up */
};

/* Begins a flight that goes by itself if g.flight_show_asked, which it takes back. */
void FlightBeginShow(void);

/* One frame of it; nothing when none goes on. True when it has ended with a landing: FlightLandByItself has been called,
   and the flight is to be left without the rest of the frame. */
bool FlightShowStep(void);

#endif
