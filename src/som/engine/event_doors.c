/* Event orders that change the map, open menus, or leave the game. */
#include "som.h"

static void pass_two(void)
{
    inc16(event_pointer);
    inc16(event_pointer);
}

/*
 * @routine C1:EAA3 EventOrderKeepDoor
 * WHAT IT DOES: Event order $0B: keeps the door last used, to come back to it later.
 * HOW: Copies its number from $010E to $0108.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderKeepDoor(void)
{
    wr16(door_kept, rd16(door_number));
    EventPassDoorOrder();
}

/*
 * @routine C1:EAAD EventOrderForgetDoor
 * WHAT IT DOES: Event order $0C: forgets the door that was kept.
 * HOW: Its number becomes 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderForgetDoor(void)
{
    wr16(door_kept, 0);
    EventPassDoorOrder();
}

/*
 * @routine C1:EAB4 EventOrderKeptDoor
 * WHAT IT DOES: Event order $0D: through the door that was kept.
 * HOW: Doors are numbers from $800 for the start routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderKeptDoor(void)
{
    inc16(event_pointer);
    (void)EventStart(rd16(door_kept) | 0x0800, 0, false);
}

/*
 * @routine C1:EAEB EventPassDoorOrder
 * WHAT IT DOES: Passes one of the orders about the kept door and ends the event's turn.
 * HOW: Counts the pointer up.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventPassDoorOrder(void)
{
    inc16(event_pointer);
}

/*
 * @routine C1:EB07 EventOrderDoor
 * WHAT IT DOES: Event orders $18 to $1B: through a door to another map.
 * HOW: The door's number is the low two bits of the order and the byte behind it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderDoor(void)
{
    pass_two();
    u16 order = rd16(scratch_e);
    (void)EventStart((W(LO(order), HI(order)) & 0x03FF) | 0x0800, 0, false);
}

/*
 * @routine C1:EB19 EventOrderPlaceAndEnd
 * WHAT IT DOES: Event order $1C: starts one of the changes with numbers from $C00 and ends the event.
 * HOW: The byte behind the order is the number.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderPlaceAndEnd(void)
{
    pass_two();
    (void)EventStart((rd16(scratch_f) & 0x00FF) | 0x0C00, 0, false);
    EventOrderEnd();
}

/*
 * @routine C1:EB2F EventOrderPlace
 * WHAT IT DOES: Event order $1D: starts one of the changes with numbers from $D00.
 * HOW: The low six bits of the byte behind the order are the number; its bit 6 goes into the lowest bit
 * of $E3, whose other low bits are cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderPlace(void)
{
    pass_two();
    u8 mode = rd8(flight_kind) & 0xF0;
    bool marked = (rd8(scratch_f) & 0x40) != 0;
    wr8(flight_kind, marked ? mode | 1 : mode);
    (void)EventStart((rd16(scratch_f) & 0x003F) | 0x0D00, 0, marked);
}

/* A change of maps to a fixed place; the event is over. */
static void leave_for(u8 mode)
{
    wr16(world_x, 0x0D80);
    wr16(world_y, 0x0D80);
    wr8(flight_kind, mode);
    (void)MapLeaveForFlight();
    EventOrderEnd();
}

/*
 * @routine C1:EB63 EventOrderSpecial
 * WHAT IT DOES: Event order $1F: the menus and other things that happen rarely.
 * HOW: By the byte behind it. 0 to 2 open a menu screen, 6 the one for saving, with the door last used;
 * after both the screen is set up again. 3 and 4 leave for a fixed place, with mode $02 or $84. 7 and
 * all from $0D on but $10 leave the game for the title program. 8 to $0B go through the party's
 * weapons, $0C sets the led hero and the event's actor up, $10 looks at the players again. 5 does
 * nothing.
 * WAITS: as the menus do.
 * Entry: x handed on to the menu for saving. Exit: nothing.
 */
void EventOrderSpecial(u8 x)
{
    pass_two();
    u8 what = rd8(scratch_f);
    if (what < 3) {
        MenuDoorOpen(0, what);
        ScreenAfterMenu();
    } else if (what == 3) {
        leave_for(0x02);
    } else if (what == 4) {
        leave_for(0x84);
    } else if (what == 5) {
        return;
    } else if (what == 6) {
        SaveDoorMenu(rd16(door_number), x);
        ScreenAfterMenu();
    } else if (what == 7) {
        BootRestartFar();
    } else if (what < 0x0C) {
        StatusDoorPartyWeapons();
    } else if (what == 0x0C) {
        u16 hero = rd16(led_hero);
        u16 actor = rd16(event_object);
        StatusDoorActorCopy(hero, actor);
    } else if (what == 0x10) {
        StatusDoorPlayers();
    } else {
        TitleDoorFromEvent();
    }
}
