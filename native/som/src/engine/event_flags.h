/* event_flags.h: the flags of the story, g.event_flags: the orders of the events about them, and who is there by them. */
#ifndef SOM_ENGINE_EVENT_FLAGS_H
#define SOM_ENGINE_EVENT_FLAGS_H

#include "engine/events.h"

/* EventCommands (events.h) */
EventGoes EventOrderFlagUp(const u8 *order);    /* flag; counts up, to 15. Of flag 0, the game's beginning, the first call only marks it */
EventGoes EventOrderFlagDown(const u8 *order);  /* flag; counts down, to 0 */
EventGoes EventOrderFlagSet(const u8 *order);   /* flag, value; the event's turn is over */
EventGoes EventOrderIfFlag(const u8 *order);    /* flag, least and most in a digit each: outside them the next two bytes are passed */
EventGoes EventOrderFlagBits(const u8 *order);
EventGoes EventOrderTwoFlags(const u8 *order);

bool EventFlagInRange(const Place *place);      /* the story has the object there now: place->flag is from flag_least to flag_most */

#endif
