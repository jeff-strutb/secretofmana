/* Event orders for the shops: the rings they open, things given and money. */
#include "som.h"

/* The byte at $99, which the ring menu is given. */
static u16 ring_number(void)
{
    return rd16(object_tiles_flip + 1) & 0x00FF;
}

/*
 * @routine C1:EAC1 EventOrderRingSecond
 * WHAT IT DOES: Event order $0E: opens the ring menu in its second special use.
 * HOW: The screen is made ready before and the actors are drawn again after it. The event's actor and
 * the byte at $99 are handed on.
 * WAITS: as the ring does.
 * Entry: y handed on. Exit: nothing.
 */
void EventOrderRingSecond(u8 y)
{
    inc16(event_pointer);
    u16 actor = rd16(event_object);
    ScreenBeforeRing();
    RingDoorEventSecond(ring_number(), actor, y);
    ScreenAfterRing();
}

/*
 * @routine C1:EAD6 EventOrderRingThird
 * WHAT IT DOES: Event order $0F: opens the ring menu in its third special use.
 * HOW: As the order before it.
 * WAITS: as the ring does.
 * Entry: y handed on. Exit: nothing.
 */
void EventOrderRingThird(u8 y)
{
    inc16(event_pointer);
    u16 actor = rd16(event_object);
    ScreenBeforeRing();
    RingDoorEventThird(ring_number(), actor, y);
    ScreenAfterRing();
}

/*
 * @routine C1:EDD2 EventOrderShop
 * WHAT IT DOES: Event order $2E: opens the ring menu in its first special use, which takes a number.
 * HOW: As the two orders above; the number is the byte behind the order.
 * WAITS: as the ring does.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderShop(void)
{
    inc16(event_pointer);
    inc16(event_pointer);
    u16 number = rd16(scratch_f) & 0x00FF;
    u16 actor = rd16(event_object);
    ScreenBeforeRing();
    RingDoorEventFirst(ring_number(), actor, number);
    ScreenAfterRing();
}

/*
 * @routine C1:EB50 EventOrderGive
 * WHAT IT DOES: Event order $1E: puts a thing into the party's bags.
 * HOW: The byte behind the order is the thing. The bag routine leaves a note whether there was room.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderGive(void)
{
    wr16(event_pointer, (u16)(rd16(event_pointer) + 2));
    u16 left = RingDoorDirectAction(rd8(scratch_f));
    EventRun((u8)left);
}

/*
 * @routine C1:EFE7 EventOrderMoney
 * WHAT IT DOES: Event orders $36 and $37: gives the party money or takes it.
 * HOW: The word behind the order is the amount; the order itself tells the far routine which of the two.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderMoney(void)
{
    u16 amount = rd16(rd24(event_pointer) + 1);
    inc16(event_pointer);
    inc16(event_pointer);
    inc16(event_pointer);
    StatusDoorMoney(amount, rd8(scratch_e));
}
