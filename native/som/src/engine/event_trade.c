/* event_trade.c: event orders for the shops: the rings they open, things given and money. */
#include "engine/event_orders.h"

#include "engine/map_screen.h"
#include "engine/object_animate.h"
#include "menu/bag_add.h"
#include "menu/ring_menu.h"
#include "menu/status_money.h"
#include "system/flow.h"

typedef enum Trade { TRADE_BUY, TRADE_SELL, TRADE_FORGE } Trade;

/* Opens a ring with the event's actor as the keeper; the screen is made ready before it, and the actors come back behind it. */
static EventGoes trade(Trade what, int shop, int order_bytes)
{
    enum { BEGIN, RING };
    static KEEP Step step;
    bool upper_palettes = !g.object_palettes_swapped;
    Progress ring = DONE;

    if (step_at(&step) == BEGIN) {
        EventPass(order_bytes);
        ScreenBeforeRing();
        step_to(&step, RING);
    }
    switch (what) {
    case TRADE_BUY:
        ring = RingShopBuy(upper_palettes, EventOwner(), shop);
        break;
    case TRADE_SELL:
        ring = RingShopSell(upper_palettes, EventOwner());
        break;
    case TRADE_FORGE:
        ring = RingForge(upper_palettes, EventOwner());
        break;
    }
    if (ring == WAITING) {
        return EVENT_STAYS;
    }
    ScreenAfterRing();
    if (what == TRADE_FORGE && g.map_has_fights) {
        ObjectLoadPartyLooks();                         /* the weapon in hand may be another one now */
    }
    step_end(&step);
    return EVENT_RESTS;
}

/*
 * @routine C1:EAC1 EventOrderRingSecond
 * WHAT IT DOES: Event order $0E: the ring for selling.
 */
EventGoes EventOrderRingSecond(const u8 *order)
{
    (void)order;
    return trade(TRADE_SELL, 0, 1);
}

/*
 * @routine C1:EAD6 EventOrderRingThird
 * WHAT IT DOES: Event order $0F: the ring of the smith.
 */
EventGoes EventOrderRingThird(const u8 *order)
{
    (void)order;
    return trade(TRADE_FORGE, 0, 1);
}

/*
 * @routine C1:EDD2 EventOrderShop
 * WHAT IT DOES: Event order $2E: the ring for buying; the byte is the number of the shop.
 */
EventGoes EventOrderShop(const u8 *order)
{
    return trade(TRADE_BUY, order[1], 2);
}

/*
 * @routine C1:EB50 EventOrderGive
 * WHAT IT DOES: Event order $1E: puts a thing into the party's bags. A flag tells whether there was room.
 */
EventGoes EventOrderGive(const u8 *order)
{
    EventPass(2);
    SaveBagAdd(order[1]);
    return EVENT_GOES_ON;
}

/*
 * @routine C1:EFE7 EventOrderMoney
 * WHAT IT DOES: Event orders $36 and $37: gives the party the money of the word behind the order, or takes it.
 */
EventGoes EventOrderMoney(const u8 *order)
{
    enum { ORDER_TAKE = 0x37 };
    u16 amount = (u16)(order[1] | order[2] << 8);

    EventPass(3);
    if (order[0] == ORDER_TAKE) {
        StatusMoneyPay(amount);
    } else {
        StatusMoneyAdd(amount);
    }
    return EVENT_RESTS;
}
