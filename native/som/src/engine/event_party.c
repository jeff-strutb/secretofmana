/* event_party.c: event orders for the whole party and for all actors: gathering, holding, showing, appearing anew. */
#include "engine/event_orders.h"

#include "engine/event_flags.h"
#include "engine/object_appear.h"
#include "engine/object_rest.h"
#include "engine/objects.h"
#include "engine/party.h"

enum { PARTY_HELD = 0x80 };             /* in g.hold_marks */

/*
 * @routine C1:E9FB EventOrderGather
 * WHAT IT DOES: Event order $03: the followers walk onto the led hero's spot, and the event waits for it.
 */
EventGoes EventOrderGather(const u8 *order)
{
    enum { GATHERS = 0x80 };

    (void)order;
    g.party_gathering = GATHERS;
    g.event_state = EVENT_WAITS_GATHER;
    for (int i = 0; i < HEROES; i++) {
        if (&g.actors[i] != g.led_hero) {
            ObjectBringToRest(&g.actors[i]);
        }
    }
    EventPass(1);
    return EVENT_RESTS;
}

/*
 * @routine C1:EA26 EventOrderPartyShow
 * WHAT IT DOES: Event orders $04 and $05: the three heroes vanish, or are seen again. The two orders do the same, so each turns round
 * what the one before did.
 */
EventGoes EventOrderPartyShow(const u8 *order)
{
    (void)order;
    for (int i = 0; i < HEROES; i++) {
        g.actors[i].look_flags ^= OBJECT_HIDDEN;
    }
    EventPass(1);
    return EVENT_RESTS;
}

/*
 * @routine C1:EA43 EventOrderPartyHold
 * WHAT IT DOES: Event order $06: the party is held for what the event does. As long as something works on one of the heroes the
 * order is done again in the event's next turn.
 */
EventGoes EventOrderPartyHold(const u8 *order)
{
    (void)order;
    g.hold_marks |= PARTY_HELD;
    if (PartyHalt()) {
        EventPass(1);
    }
    return EVENT_RESTS;
}

/*
 * @routine C1:EA4E EventOrderPartyFree
 * WHAT IT DOES: Event order $07: the party is free again.
 */
EventGoes EventOrderPartyFree(const u8 *order)
{
    (void)order;
    g.hold_marks &= (u8)~PARTY_HELD;
    EventPass(1);
    return EVENT_RESTS;
}

/*
 * @routine C1:EA59 EventOrderWaitActors
 * WHAT IT DOES: Event order $08: waits until every actor has done what the event told him.
 */
EventGoes EventOrderWaitActors(const u8 *order)
{
    (void)order;
    g.event_state = EVENT_WAITS_ACTORS;
    EventPass(1);
    return EVENT_RESTS;
}

/*
 * @routine C1:EA84 EventActorAgain
 * WHAT IT DOES: Sets one actor of the map up again unless he is there and the story has him there now.
 */
static void EventActorAgain(Actor *a)
{
    if (a->state != ACTOR_FREE && EventFlagInRange(object_place(a))) {
        return;
    }
    ObjectReplace(a);
}

/*
 * @routine C1:EA62 EventOrderActorsAgain
 * WHAT IT DOES: Event order $09: looks again who is to be on the map, after flags have changed. The last record comes first.
 */
EventGoes EventOrderActorsAgain(const u8 *order)
{
    int count = g.map_has_fights ? HEROES + ENEMIES : ACTORS;

    (void)order;
    for (int i = count - 1; i >= HEROES; i--) {
        EventActorAgain(&g.actors[i]);
    }
    EventPass(1);
    return EVENT_RESTS;
}
