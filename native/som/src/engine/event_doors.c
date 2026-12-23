/* event_doors.c: event orders that change the map, open menus, or leave the game. */
#include "engine/event_orders.h"

#include "engine/chests.h"
#include "engine/flight_shows.h"
#include "engine/map_leave.h"
#include "engine/map_screen.h"
#include "menu/actor_timers.h"
#include "menu/menu_loop.h"
#include "menu/party_records.h"
#include "menu/text_start.h"
#include "sprite/unpacker.h"
#include "system/flow.h"

/*
 * @routine C1:EAA3 EventOrderKeepDoor
 * WHAT IT DOES: Event order $0B: keeps the door last used, to come back to it later.
 */
EventGoes EventOrderKeepDoor(const u8 *order)
{
    (void)order;
    g.door_kept = g.door_number;
    EventPass(1);
    return EVENT_RESTS;
}

/*
 * @routine C1:EAAD EventOrderForgetDoor
 * WHAT IT DOES: Event order $0C: forgets the door that was kept.
 */
EventGoes EventOrderForgetDoor(const u8 *order)
{
    (void)order;
    g.door_kept = 0;
    EventPass(1);
    return EVENT_RESTS;
}

/* Event order $3E, which the original does not have: the door to come back to is the one of the two bytes behind it, the high one first. */
EventGoes EventOrderSetKeptDoor(const u8 *order)
{
    g.door_kept = (u16)(order[1] << 8 | order[2]);
    EventPass(3);
    return EVENT_RESTS;
}

/*
 * @routine C1:EAB4 EventOrderKeptDoor
 * WHAT IT DOES: Event order $0D: through the door that was kept.
 */
EventGoes EventOrderKeptDoor(const u8 *order)
{
    (void)order;
    EventPass(1);
    EventStart(g.door_kept | EVENT_DOORS);
    return EVENT_RESTS;
}

/*
 * @routine C1:EB07 EventOrderDoor
 * WHAT IT DOES: Event orders $18 to $1B: through a door to another map. Its number is the low two bits of the order and the byte
 * behind it.
 */
EventGoes EventOrderDoor(const u8 *order)
{
    EventPass(2);
    EventStart((u16)((order[0] & 3) << 8 | order[1] | EVENT_DOORS));
    return EVENT_RESTS;
}

/*
 * @routine C1:EB19 EventOrderPlaceAndEnd
 * WHAT IT DOES: Event order $1C: leaves the map for a scene over the world, and ends the event. The byte is the scene's place.
 */
EventGoes EventOrderPlaceAndEnd(const u8 *order)
{
    EventPass(2);
    EventStart(order[1] | EVENT_PLACES);
    EventEnd();
    return EVENT_RESTS;
}

/*
 * @routine C1:EB2F EventOrderPlace
 * WHAT IT DOES: Event order $1D: a flight by itself to a place, whose number is the low six bits of the byte.
 * HOW: Bit 6 sets FLIGHT_TO_GOAL; the other low bits of g.flight_kind go.
 */
EventGoes EventOrderPlace(const u8 *order)
{
    enum { NUMBER = 0x3F, TO_GOAL = 0x40, KIND_KEPT = 0xF0 };

    EventPass(2);
    g.flight_kind = (u8)((g.flight_kind & KIND_KEPT) | (order[1] & TO_GOAL ? FLIGHT_TO_GOAL : 0));
    EventStart((order[1] & NUMBER) | EVENT_FLIGHTS);
    return EVENT_RESTS;
}

/* A flight by itself from a fixed place; the event is over. */
static void leave_for(u8 flight_kind)
{
    enum { PLACE = 0x0D80 };

    g.world_x = PLACE;
    g.world_y = PLACE;
    g.flight_kind = flight_kind;
    MapLeaveForFlight();
    EventEnd();
}

/*
 * @routine C1:EB63 EventOrderSpecial
 * WHAT IT DOES: Event order $1F: the menus and other things that happen rarely, by the byte behind it.
 * HOW: 0 to 2 let the player name a hero, 6 opens the menu for saving, with the door last used; behind both the map's picture is
 * there again. 3 and 4 leave for a flight by itself. 7 starts the game again, all from $0D on but $10 the end of the story. 8 to $0B
 * give each hero the party's weapon of his kind, $0C opens a chest, the event's actor, $10 marks the place. 5 does nothing.
 */
EventGoes EventOrderSpecial(const u8 *order)
{
    enum {
        NAME_LAST = 2, FLIGHT_FIRST, FLIGHT_SECOND, NOTHING, SAVE, START_AGAIN, WEAPONS, WEAPONS_LAST = 0x0B, CHEST, MARK_PLACE = 0x10
    };
    enum { BEGIN, IN_MENU };
    static KEEP Step step;
    u8 what = order[1];

    if (step_at(&step) == BEGIN) {
        EventPass(2);
        step_to(&step, IN_MENU);
    }
    if (what <= NAME_LAST || what == SAVE) {
        if ((what == SAVE ? SaveMenuOpen(g.door_number) : MenuRun(MENU_NAME, what)) == WAITING) {
            return EVENT_STAYS;
        }
        ScreenAfterMenu();
        step_end(&step);
        return EVENT_RESTS;
    }
    step_end(&step);

    if (what == FLIGHT_FIRST) {
        leave_for(FLIGHT_CIRCLES_FIRST);
    } else if (what == FLIGHT_SECOND) {
        leave_for(FLIGHT_LAND_UP | FLIGHT_CIRCLES_SECOND);
    } else if (what == START_AGAIN) {
        BootTitleFirst();
        return EVENT_LEAVES;
    } else if (what >= WEAPONS && what <= WEAPONS_LAST) {
        StatusPartyWeapons();
    } else if (what == CHEST) {
        StatusChestOpen(g.led_hero, EventOwner());
    } else if (what == MARK_PLACE) {
        StatusPlaceMark();
    } else if (what != NOTHING) {
        BootTitleSecond();
        return EVENT_LEAVES;
    }
    return EVENT_RESTS;
}
