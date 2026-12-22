/* Event orders for the whole party: gathering, holding, showing. */
#include "som.h"

enum { HERO_1 = 0, HERO_2 = 0x200, HERO_3 = 0x400, FIRST_ENEMY = 0x600, RECORD = 0x200 };

/*
 * @routine C1:E9FB EventOrderGather
 * WHAT IT DOES: Event order $03: the followers walk onto the led hero's spot.
 * HOW: Sets $4E and the state that waits for it, and brings the two heroes who are not led to rest.
 * WAITS: no; the wait is a state of the event.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderGather(void)
{
    enum { WAITS_FOR_GATHER = 0x80 };

    struct r_a16_y16_v rest = { WAITS_FOR_GATHER, 0, false };
    wr8(party_gathering, 0x80);
    wr8(event_state, WAITS_FOR_GATHER);
    for (u16 hero = HERO_1; hero <= HERO_3; hero += RECORD) {
        if (rd16(led_hero) != hero) {
            rest = ObjectBringToRest(rest.a, hero, rest.y);
        }
    }
    inc16(event_pointer);
}

/*
 * @routine C1:EA26 EventOrderPartyShow
 * WHAT IT DOES: Event orders $04 and $05: turns bit 7 of $0E over in the records of the three heroes.
 * HOW: The two orders do the same.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderPartyShow(void)
{
    wr8(object_look_flags, rd8(object_look_flags) ^ 0x80);
    wr8(girl_look_flags, rd8(girl_look_flags) ^ 0x80);
    wr8(sprite_child_look_flags, rd8(sprite_child_look_flags) ^ 0x80);
    inc16(event_pointer);
}

/*
 * @routine C1:EA43 EventOrderPartyHold
 * WHAT IT DOES: Event order $06: the party is held for what the event does.
 * HOW: Sets bit 7 of $F1 and stops the heroes. As long as one of them is still busy the order is not
 * passed, and is done again in the next frame.
 * WAITS: no; it looks once a frame.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderPartyHold(void)
{
    set8(hold_marks, 0x80);
    if (!PartyHalt()) {
        EventPassByte();
    }
}

/*
 * @routine C1:EA4E EventOrderPartyFree
 * WHAT IT DOES: Event order $07: the party is free again.
 * HOW: Clears bit 7 of $F1 and passes the order.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderPartyFree(void)
{
    clear8(hold_marks, 0x80);
    EventPassByte();
}

/*
 * @routine C1:EA54 EventPassByte
 * WHAT IT DOES: Passes an order of one byte and ends the event's turn.
 * HOW: Counts the pointer up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventPassByte(void)
{
    inc16(event_pointer);
}

/*
 * @routine C1:EA59 EventOrderWaitActors
 * WHAT IT DOES: Event order $08: waits until every actor has done what the event told him.
 * HOW: State $85, which looks at $42 of all records.
 * WAITS: no; the wait is a state of the event.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderWaitActors(void)
{
    enum { WAITS_FOR_ACTORS = 0x85 };

    wr8(event_state, WAITS_FOR_ACTORS);
    inc16(event_pointer);
}

/*
 * @routine C1:EA62 EventOrderActorsAgain
 * WHAT IT DOES: Event order $09: looks again who is to be on the map, after flags have changed.
 * HOW: Goes through the records behind the heroes from the last down; with bit 7 of $ED set there are
 * three of them, else nine.
 * WAITS: no.
 * Entry: a is not used. Exit: nothing.
 */
void EventOrderActorsAgain(u8 a)
{
    enum { LAST_OF_NINE = 0x1600, LAST_OF_THREE = 0x0A00 };

    (void)a;
    u16 actor = rd8(map_has_fights) & 0x80 ? LAST_OF_THREE : LAST_OF_NINE;
    do {
        wr16(work_a, actor);
        EventActorAgain(actor);
        actor = (u16)(rd16(work_a) - RECORD);
    } while (actor >= FIRST_ENEMY);
    inc16(event_pointer);
}

/*
 * @routine C1:EA84 EventActorAgain
 * WHAT IT DOES: Sets one actor of the map up again unless he is there and rightly so.
 * HOW: The record's $34 leads to the flag, and the span of its values, for which the actor is there.
 * WAITS: no.
 * Entry: x the actor's record. Exit: nothing.
 */
void EventActorAgain(u16 x)
{
    if (rd8(object_state + x) != 0) {
        if (EventFlagInRange(rd16(object_place + x)).c) {
            return;
        }
    }
    ObjectReplace(x);
}
