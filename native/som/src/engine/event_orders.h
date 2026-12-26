/* event_orders.h: the orders of the events, for the table in event_reader.c. All are EventCommands (events.h). */
#ifndef SOM_ENGINE_EVENT_ORDERS_H
#define SOM_ENGINE_EVENT_ORDERS_H

#include "engine/events.h"

/* event_party.c */
EventGoes EventOrderGather(const u8 *order);
EventGoes EventOrderPartyShow(const u8 *order);
EventGoes EventOrderPartyHold(const u8 *order);
EventGoes EventOrderPartyFree(const u8 *order);
EventGoes EventOrderWaitActors(const u8 *order);
EventGoes EventOrderActorsAgain(const u8 *order);

/* event_actors.c */
EventGoes EventOrderJoin(const u8 *order);
EventGoes EventOrderLeave(const u8 *order);
EventGoes EventOrderHeal(const u8 *order);
EventGoes EventOrderAnimate(const u8 *order);
EventGoes EventOrderAnimateFree(const u8 *order);
EventGoes EventOrderWalk(const u8 *order);
EventGoes EventOrderShowHealth(const u8 *order);
EventGoes EventOrderSetValue(const u8 *order);
EventGoes EventOrderTurn(const u8 *order);
EventGoes EventOrderSetFrame(const u8 *order);

/* event_doors.c */
EventGoes EventOrderKeepDoor(const u8 *order);
EventGoes EventOrderForgetDoor(const u8 *order);
EventGoes EventOrderSetKeptDoor(const u8 *order);
EventGoes EventOrderIfWeaponMissing(const u8 *order);
EventGoes EventOrderKeptDoor(const u8 *order);
EventGoes EventOrderDoor(const u8 *order);
EventGoes EventOrderPlaceAndEnd(const u8 *order);
EventGoes EventOrderPlace(const u8 *order);
EventGoes EventOrderSpecial(const u8 *order);

/* event_trade.c */
EventGoes EventOrderRingSecond(const u8 *order);
EventGoes EventOrderRingThird(const u8 *order);
EventGoes EventOrderShop(const u8 *order);
EventGoes EventOrderGive(const u8 *order);
EventGoes EventOrderMoney(const u8 *order);

/* event_screen.c */
EventGoes EventOrderMapPiecesAll(const u8 *order);
EventGoes EventOrderMapPiece(const u8 *order);
EventGoes EventOrderEffect(const u8 *order);
EventGoes EventOrderBackColour(const u8 *order);
EventGoes EventOrderSound(const u8 *order);
EventGoes EventOrderText(const u8 *order);

/* event_tests.c */
EventGoes EventChoose(const u8 *order, int bytes, bool holds);  /* passes a test of so many bytes, and if it does not hold the order behind it */
EventGoes EventOrderIfHeroLeads(const u8 *order);
EventGoes EventOrderIfPlayer(const u8 *order);
EventGoes EventOrderIfPlayers(const u8 *order);
EventGoes EventOrderIfValue(const u8 *order);
EventGoes EventOrderNothing(const u8 *order);

/* The values of an actor that orders $39 and $49 to $4E speak of. tools/convert/object_life.c writes these numbers where the
   original had places in the record, and lets no other pass. */
typedef enum EventValue {
    VALUE_KIND, VALUE_LEVEL, VALUE_HIT_POINTS_LOW, VALUE_HIT_POINTS_HIGH, VALUE_CONDITION_LOW, VALUE_CONDITION_HIGH, VALUE_CHARGE,
    VALUE_TARGET, VALUE_WEAPON_IN_HAND,
    VALUE_WEAPON_TYPE,                                  /* and in bit 7 whether it is the second weapon */
    VALUE_SPELLS,                                       /* and the seven behind it: one for each spirit */
    EVENT_VALUES = VALUE_SPELLS + 8
} EventValue;
/* An actor's value, to be read or changed. Ends the run with a message for a number that is none. */
u8 EventValueOf(const Actor *a, u8 which);
void EventSetValue(Actor *a, u8 which, u8 value);

/* event_reader.c */
void EventEnd(void);                                    /* the event is over, for orders that end it as well */

/* event_waits.c */
bool EventWaitOver(void);                               /* whether what g.event_state waits for has come */
void EventWaitForFrames(u8 frames);
void EventWaitForText(void);                            /* the text machine works for the event from now on, until EventTextOver() */
bool EventTextRuns(void);
void EventTextOver(void);
void EventHaltHero(Actor *hero);                        /* the led hero stands still, with an empty recharge figure */

#endif
