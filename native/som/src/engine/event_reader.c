/* event_reader.c: events: starting them by number and reading them order by order. */
#include "engine/event_orders.h"

#include "data/data.h"
#include "engine/event_flags.h"
#include "engine/map_leave.h"
#include "engine/map_return.h"
#include "engine/screen_fades.h"
#include "system/flow.h"

/* Both outlive a change of maps, as g.event_state does. */
static KEEP const u8 *event_pointer;    /* the order whose turn it is */
static KEEP const u8 *return_pointer;   /* where the event goes on that called this one; only one is kept */
KEPT_LINK(event_pointer);
KEPT_LINK(return_pointer);

/* An event may go on: the presses noted for the three players are forgotten. */
static void forget_presses(void)
{
    for (int player = 0; player < COUNT(g.pads_pressed); player++) {
        g.pads_pressed[player] = 0;
    }
}

void EventsForgetAll(void)
{
    g.event_state = EVENT_NONE;
    event_pointer = NULL;
    return_pointer = NULL;
}

/* Reads on with another event. */
static void read_event(int number)
{
    enum { IN_FIRST = 0x400 };

    if (number < IN_FIRST) {
        event_pointer = data_at(SET_EVENTS_FIRST, data.event_starts_low[number]);
    } else {
        event_pointer = data_at(SET_EVENTS_SECOND, data.event_starts_high[number - IN_FIRST]);
    }
    g.event_state = EVENT_READS;
}

/* The first event of a row begins: the led hero's player is held, and the hero stands still. */
static void begin_event(int number)
{
    enum { DOES_NOT_COUNT = 0x80 };
    Actor *hero = g.led_hero;

    read_event(number);
    forget_presses();
    if (hero->player != 0) {
        g.player_hero_bits[hero->player - 1] |= DOES_NOT_COUNT;
    }
    if (g.leave_state == 0) {
        hero->speed_x = 0;
        hero->speed_y = 0;
        hero->rise = 0;
    }
    EventHaltHero(hero);
}

/* A door between maps has four bytes: the map in nine bits, the column in seven, the row, the way out and the way the heroes face. */
static void use_door(int number)
{
    enum { FACING_GIVEN = 0x80, FACING_AT = 5, WAY = 0x1F };
    const u8 *door = &data.doors[number * 4];

    MapNoteReturnAndKeep();
    g.door_number = (u16)number;
    g.map_number = (u16)(door[0] | (door[1] & 1) << 8);
    g.map_next_x = door[1] >> 1;
    g.map_next_y = door[2];
    g.leave_way = door[3] & WAY;
    g.arrive_facing = door[3] & FACING_GIVEN ? door[3] >> FACING_AT & 3 : ARRIVE_AS_BEFORE;
    g.leave_state = LEAVING_MAP;
    g.map_arrival_kind = 0;
}

/* A place in the world in steps of 16 dots, across in the low byte. */
static void set_place(u16 place)
{
    g.world_x = (u16)((place & 0xFF) << 4);
    g.world_y = (u16)((place >> 8) << 4);
}

/*
 * @routine C1:E77B EventStart
 * @routine C1:E753 EventStartFromActor
 * @routine C1:E76D EventStartFar
 * WHAT IT DOES: Starts what a number stands for: an event, a door to another map, or a flight.
 * HOW: Below $800 an event, unless one is running. From $800 a door: map, place and way of arriving come from the table of the doors.
 * From $C00 a scene and from $D00 a flight, each to a place out of a table, unless a flight is about to begin already. Above
 * $D80 nothing. The presses are forgotten in every case.
 */
void EventStart(u16 number)
{
    if (number < EVENT_DOORS) {
        if (g.event_state == EVENT_NONE) {
            begin_event(number);
        }
    } else if (number < EVENT_PLACES) {
        use_door(number - EVENT_DOORS);
    } else if (number < EVENT_NUMBERS_END && !(g.leave_state & LEAVING_FOR_FLIGHT)) {
        if (number < EVENT_FLIGHTS) {
            set_place(data.flight_places[number - EVENT_PLACES]);
            g.flight_heading = 0;
            g.map_arrival_kind = ARRIVAL_ENDS_MAP;
            MapNoteReturn();
        } else {
            const u16le *change = &data.map_change_places[(number - EVENT_FLIGHTS) * 2];

            set_place(change[0]);
            g.flight_goal_x = (u8)change[1];
            g.flight_goal_y = (u8)(change[1] >> 8);
            MapLeaveForFlight();
        }
    }
    forget_presses();
}

/*
 * @routine C1:E9C4 EventOrderEnd
 * WHAT IT DOES: The event is over: nobody is held any more, the party does not gather, and the three players' buttons count again.
 */
void EventEnd(void)
{
    enum { DOES_NOT_COUNT = 0x80 };

    g.hold_marks = 0;
    g.event_state = EVENT_NONE;
    g.party_gathering = 0;
    g.event_object = NULL;
    forget_presses();
    for (int player = 0; player < COUNT(g.player_hero_bits); player++) {
        g.player_hero_bits[player] &= (u8)~DOES_NOT_COUNT;
    }
}

/* Event order $00. */
static EventGoes EventOrderEnd(const u8 *order)
{
    (void)order;
    EventEnd();
    return EVENT_RESTS;
}

/*
 * @routine C1:EA54 EventPassByte
 * @routine C1:EAEB EventPassDoorOrder
 * WHAT IT DOES: Passes an order of so many bytes.
 */
void EventPass(int bytes)
{
    event_pointer += bytes;
}

/*
 * @routine C1:E9E7 EventOrderPause
 * WHAT IT DOES: Event order $01: nothing until the event's next turn.
 */
static EventGoes EventOrderPause(const u8 *order)
{
    (void)order;
    EventPass(1);
    return EVENT_RESTS;
}

/*
 * @routine C1:E9EC EventOrderReturn
 * WHAT IT DOES: Event order $02: back into the event that called this one.
 */
static EventGoes EventOrderReturn(const u8 *order)
{
    (void)order;
    event_pointer = return_pointer;
    return EVENT_GOES_ON;
}

/* The number of the other event: the low three bits of the order and the byte behind it. */
static int other_event(const u8 *order)
{
    return (order[0] & 7) << 8 | order[1];
}

/*
 * @routine C1:EAF0 EventOrderJump
 * WHAT IT DOES: Event orders $10 to $17: goes over to another event, which starts as a fresh one.
 */
static EventGoes EventOrderJump(const u8 *order)
{
    begin_event(other_event(order));
    return EVENT_GOES_ON;
}

/*
 * @routine C1:EBF2 EventOrderCall
 * WHAT IT DOES: Event orders $20 to $27: does another event and comes back.
 */
static EventGoes EventOrderCall(const u8 *order)
{
    return_pointer = order + 2;
    read_event(other_event(order));
    return EVENT_GOES_ON;
}

/*
 * @routine C1:EC1A EventOrderWait
 * WHAT IT DOES: Event order $28: waits a number of frames, or with 0 for a button of the player who leads the party.
 */
static EventGoes EventOrderWait(const u8 *order)
{
    if (order[1] == 0) {
        g.event_state = EVENT_WAITS_BUTTON;
        if (g.led_hero->player != 0) {
            g.pads_pressed[g.led_hero->player - 1] = 0;
        }
    } else {
        EventWaitForFrames(order[1]);
    }
    EventPass(2);
    return EVENT_RESTS;
}

/* The orders by their number. All from $50 on share one more, the text. */
enum { ORDER_TEXT = 0x50 };
static const EventCommand event_orders[ORDER_TEXT] = {
    [0x00] = EventOrderEnd,
    [0x01] = EventOrderPause,
    [0x02] = EventOrderReturn,
    [0x03] = EventOrderGather,
    [0x04] = EventOrderPartyShow,
    [0x05] = EventOrderPartyShow,
    [0x06] = EventOrderPartyHold,
    [0x07] = EventOrderPartyFree,
    [0x08] = EventOrderWaitActors,
    [0x09] = EventOrderActorsAgain,
    [0x0A] = EventOrderMapPiecesAll,
    [0x0B] = EventOrderKeepDoor,
    [0x0C] = EventOrderForgetDoor,
    [0x0D] = EventOrderKeptDoor,
    [0x0E] = EventOrderRingSecond,
    [0x0F] = EventOrderRingThird,
    [0x10] = EventOrderJump, EventOrderJump, EventOrderJump, EventOrderJump,
    [0x14] = EventOrderJump, EventOrderJump, EventOrderJump, EventOrderJump,
    [0x18] = EventOrderDoor, EventOrderDoor, EventOrderDoor, EventOrderDoor,
    [0x1C] = EventOrderPlaceAndEnd,
    [0x1D] = EventOrderPlace,
    [0x1E] = EventOrderGive,
    [0x1F] = EventOrderSpecial,
    [0x20] = EventOrderCall, EventOrderCall, EventOrderCall, EventOrderCall,
    [0x24] = EventOrderCall, EventOrderCall, EventOrderCall, EventOrderCall,
    [0x28] = EventOrderWait,
    [0x29] = EventOrderFlagUp,
    [0x2A] = EventOrderFlagDown,
    [0x2B] = EventOrderJoin,
    [0x2C] = EventOrderLeave,
    [0x2D] = EventOrderEffect,
    [0x2E] = EventOrderShop,
    [0x2F] = EventOrderHeal,
    [0x30] = EventOrderFlagSet,
    [0x31] = EventOrderAnimate,
    [0x32] = EventOrderWalk,
    [0x33] = EventOrderBackColour,
    [0x34] = EventOrderAnimateFree,
    [0x35] = EventOrderShowHealth,
    [0x36] = EventOrderMoney,
    [0x37] = EventOrderMoney,
    [0x38] = EventOrderIfHeroLeads,
    [0x39] = EventOrderSetValue,
    [0x3A] = EventOrderSetFrame,
    [0x3B] = EventOrderIfPlayer,
    [0x3C] = EventOrderIfPlayers,
    [0x3D] = EventOrderNothing, EventOrderNothing, EventOrderNothing,
    [0x40] = EventOrderSound,
    [0x41] = EventOrderMapPiece,
    [0x42] = EventOrderIfFlag,
    [0x43] = EventOrderFlagBits,
    [0x44] = EventOrderNothing, EventOrderNothing, EventOrderNothing, EventOrderNothing,
    [0x48] = EventOrderTwoFlags,
    [0x49] = EventOrderIfValue, EventOrderIfValue, EventOrderIfValue,
    [0x4C] = EventOrderIfValue, EventOrderIfValue, EventOrderIfValue,
    [0x4F] = EventOrderNothing
};

/* While the screen fades, the map is being left or the logo is there, no event goes on. */
static bool events_rest(void)
{
    return (g.screen_effects & SCREEN_FADES) || g.leave_state != 0 || g.logo_stage != LOGO_OFF
        || (g.map_arrival_kind & ARRIVAL_ENDS_MAP);
}

/* If the event waits, has what it waits for come? Behind a text it goes on where the text ended. */
static bool wait_is_over(void)
{
    if (g.event_state == EVENT_READS) {
        return true;
    }
    if (!EventWaitOver()) {
        return false;
    }
    if (g.event_state == EVENT_WAITS_TEXT) {
        event_pointer = g.text_pointer;
    }
    g.event_state = EVENT_READS;
    return true;
}

/*
 * @routine C1:E8D3 EventRun
 * @routine C1:E8C7 EventRunFar
 * @routine C1:F2F5 EventWaitText
 * WHAT IT DOES: The heart of the events: looks whether a wait is over, and does the next orders until one ends the turn.
 * HOW: An order that has opened something is called again in each frame, with the place where it stands, until that is over.
 */
EventTurn EventRun(void)
{
    enum { NEXT, IN_ORDER };
    static KEEP Step step;
    static KEEP const u8 *order;
    KEPT_LINK(order);

    for (;;) {
        if (step_at(&step) == NEXT) {
            if (events_rest() || !wait_is_over()) {
                return EVENT_TURN_OVER;
            }
            order = event_pointer;
        }
        EventGoes goes = order[0] < ORDER_TEXT ? event_orders[order[0]](order) : EventOrderText(order);

        step_to(&step, goes == EVENT_STAYS ? IN_ORDER : NEXT);
        switch (goes) {
        case EVENT_GOES_ON:
            break;
        case EVENT_RESTS:
            return EVENT_TURN_OVER;
        case EVENT_STAYS:
            return EVENT_HAS_SCREEN;
        case EVENT_LEAVES:
            return EVENT_LEFT_MAP;
        }
    }
}
