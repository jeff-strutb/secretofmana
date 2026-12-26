/* events.h: the events of the story: starting them by number and reading them order by order. */
#ifndef SOM_ENGINE_EVENTS_H
#define SOM_ENGINE_EVENTS_H

#include "system/state.h"

/* The numbers EventStart takes. */
enum { EVENT_ALL_DEAD = 0x7FF, EVENT_DOORS = 0x800, EVENT_PLACES = 0xC00, EVENT_FLIGHTS = 0xD00, EVENT_NUMBERS_END = 0xD80 };

/*
 * Starts what a number stands for: an event, unless one is running; a door to another map; a scene or a flight to a
 * place. The originals EventStartFar, EventStartFromActor and EventDoorStart are this one.
 */
void EventStart(u16 number);

/* The running event's turn in this frame. */
typedef enum EventTurn {
    EVENT_TURN_OVER,            /* the frame goes on */
    EVENT_HAS_SCREEN,           /* a menu, a ring or a show the event opened is on the screen: nothing else of the map has a
                                   turn, and the next frame begins with EventRun again, whatever g.frame_turn is */
    EVENT_LEFT_MAP              /* flow_leave_for() was called: the map is over */
} EventTurn;
EventTurn EventRun(void);
int EventPlayer(void);                  /* the player, from 0, whose buttons the running event waits for */
bool EventBeforeFlight(void);           /* the party is to fly off and has to wait for an event */
bool EventButtonCame(void);             /* the running event waits for a button, and it has been pressed */

/* The language turns (system/language.c), if it can: the page that waits for a button is told again. */
bool EventCanTurnLanguage(void);
void EventTurnLanguage(void);

/* The text of the running event, or without an event the messages of the fight; in every frame. */
void EventTextStep(void);

/* What a new map forgets: whose event it was, its text and the frames it waited. The event itself goes on. */
void EventsForgetMap(void);

/* What a new game forgets: no event is under way, and none waits to be gone back to. */
void EventsForgetAll(void);

/* ---- the orders ---- */
/* What follows an order. */
typedef enum EventGoes {
    EVENT_GOES_ON,              /* the next order at once */
    EVENT_RESTS,                /* the next one in the event's next turn */
    EVENT_STAYS,                /* not over: EVENT_HAS_SCREEN until it is */
    EVENT_LEAVES                /* EVENT_LEFT_MAP */
} EventGoes;
/* An order is given the place of its own first byte and goes past itself with EventPass. One that is not over is called
   again in the next frame with the same place, and keeps where it is in a Step. */
typedef EventGoes (*EventCommand)(const u8 *order);
void EventPass(int bytes);
/* Goes past an order that tests something, of so many bytes. When it does not hold, the order behind it is passed as well. */
void EventPassTest(const u8 *order, int bytes, bool holds);

/* Whom an order means: 0 the led hero, 1 to 12 an actor, from 0x80 on the one the event belongs to (the boy, when it
   belongs to nobody). */
Actor *EventWhom(u8 who);
Actor *EventOwner(void);                                /* the latter */

/* ---- for the text window ---- */
void ScreenWindowColours(void);                         /* its colours are put in place; an end of a colour under way is dropped */

/* The orders about the story's flags are in engine/event_flags.h, all others in engine/event_orders.h. */

#endif
