/* shop_trade.c: the shop: buying, selling, and the smith's work on weapons. */
#include "menu/shop.h"

#include "audio/orders.h"
#include "data/data.h"
#include "menu/actor_values.h"
#include "menu/bag_add.h"
#include "menu/ring.h"
#include "menu/ring_list.h"
#include "menu/ring_open.h"
#include "menu/ring_wait.h"
#include "plus/fashion.h"
#include "plus/plus.h"

enum { GEAR_CODES = 0x7B, ITEM_CODES = 0xBA };          /* a shop's codes for armour and for items */

/*
 * @routine C0:7C86 MoneyIsShort
 * WHAT IT DOES: Tells whether the money is not enough for a price.
 */
static bool MoneyIsShort(int price)
{
    return g.party_money < (u32)price;
}

/*
 * @routine C0:7D0D MoneyPay
 * WHAT IT DOES: Takes a price from the money, which is enough.
 */
static void MoneyPay(int price)
{
    g.party_money -= (u32)price;
}

/*
 * @routine C0:7D34 MoneyEarn
 * WHAT IT DOES: Adds a price to the money, up to 9,999,999.
 */
static void MoneyEarn(int price)
{
    enum { MOST = 9999999 };

    g.party_money += (u32)price;
    if (g.party_money > MOST)
        g.party_money = MOST;
}

/*
 * @routine C0:7CD4 ShopPriceForTrade
 * WHAT IT DOES: Makes the listed price the one that is paid.
 * HOW: Buying costs the listed price, or twice that with one shopkeeper, whom his kind tells. For something sold the shop
 * gives two thirds, rounded down to an even sum. No price stays none, and the smith's are as listed.
 */
int ShopPriceForTrade(int listed)
{
    enum { DEAR_KEEPER = 0x99 };

    if (listed == SHOP_NO_PRICE)
        return listed;
    if (ring.menu == RING_MENU_BUY && ring.keeper->kind == DEAR_KEEPER && !plus(PLUS_NO_NEKO_PRICE_GOUGING))
        return (u16)(listed * 2);       /* original: a price has 16 bits, so from 32768 on twice as much would be less */
    if (ring.menu == RING_MENU_SELL)
        return listed / 3 * 2;
    return listed;
}

/*
 * @routine C0:7CA5 ShopPrice
 * WHAT IT DOES: Looks up the price of a thing by the shops' code for it, and makes it the one for this trade.
 */
static int ShopPrice(int code)
{
    const ShopKind *kind = data.shop_kinds;

    while (code < kind->first_code)
        kind++;
    return ShopPriceForTrade(data.thing_prices[kind->first_price + code - kind->first_code]);
}

/*
 * @routine C0:7B00 ShopShowMoney
 * WHAT IT DOES: Plays the sound of a trade and writes the sum of money anew, twice, as the original does.
 */
static Progress ShopShowMoney(void)
{
    enum { BEGIN, ONCE, TWICE };
    static KEEP Step step;

    switch (step_at(&step)) {
    case BEGIN:
        ShopRingSoundTrade();
        step_to(&step, ONCE);
        /* fall through */
    case ONCE:
        if (ShopRingWriteMoney() == WAITING)
            return WAITING;
        step_to(&step, TWICE);
        break;
    }
    return ShopRingWriteMoney() == WAITING ? WAITING : step_end(&step);
}

/* How a trade ends, once the player has said yes. */
typedef enum TradeEnd {
    TRADE_DONE,                         /* thanks */
    TRADE_REFUSED,                      /* with a text that says why */
    TRADE_SOLD_OUT                      /* the party has nothing left to sell, and nothing is said */
} TradeEnd;

/*
 * @routine C0:7D83 ShopPackBought
 * WHAT IT DOES: Puts a bought thing into the bags; false if there was no room.
 */
static bool ShopPackBought(int code)
{
    u8 *refusal = &g.event_flags[FLAG_PACK_OR_MONEY_REFUSAL];

    SaveBagAdd(code >= ITEM_CODES ? code - ITEM_CODES + GIVE_ITEM : code - GEAR_CODES + GIVE_ARMOUR);
    bool taken = *refusal == PACK_TOOK_IT;
    *refusal = 0;
    return taken;
}

/*
 * @routine C0:7AD1 ShopBuy
 * @routine C0:7C7B ShopCheckPrice
 * @routine C0:7B0D ShopNoMoney
 * @routine C0:7B12 ShopNoRoom
 * WHAT IT DOES: Buys the thing at the top: looks at the money and at the room in the bags, and takes the price.
 */
static TradeEnd ShopBuy(ShopText *why)
{
    int code = ring.goods[ring.entry];
    int price = ShopPrice(code);

    if (MoneyIsShort(price)) {
        *why = SHOP_TEXT_NO_MONEY;
        return TRADE_REFUSED;
    }
    if (!ShopPackBought(code)) {
        *why = SHOP_TEXT_NO_ROOM;
        return TRADE_REFUSED;
    }
    MoneyPay(price);
    return TRADE_DONE;
}

/*
 * @routine C0:7DB1 ShopTakeSold
 * @routine C0:7E2A PackTaken
 * WHAT IT DOES: Takes a sold thing out of the bags, and off whoever wears it. The ring is made anew only when the place has
 * become free.
 * HOW: Original: whatever kind of armour is sold, the wearer gets the number that means no body armour. Its record is the
 * same as those that mean no helmet and no accessory. An empty place that was sold (see ShopSell) stays as it is; the
 * original goes round there through seven counts of an item that does not exist before the place is empty again.
 */
static void ShopTakeSold(int row, int place)
{
    enum { NO_ARMOUR = 0x15 };
    PackPlace *sold = &g.pack[place];

    if (sold->thing == PACK_FREE)
        return;
    if (row == PACK_ITEMS) {
        sold->count--;
        if (sold->count != 0)
            return;
    } else if (sold->wearer != 0) {
        Actor *wearer = &g.actors[sold->wearer - 1];
        wearer->armour[ring.kind - RING_HELMETS] = NO_ARMOUR;
        plus_dress_anew(wearer);
        StatusActorUpdate(wearer);
    }
    ring.trading = false;
    PackCloseUp(place, row + (row == PACK_ITEMS ? PACK_ITEM_PLACES : PACK_ROW_USED));
}

/*
 * @routine C0:7E12 PackCloseUp
 * WHAT IT DOES: Closes the gap where a thing was taken from the bags: what stands behind it moves up, and the last place
 * becomes free.
 */
void PackCloseUp(int place, int end)
{
    for (; place + 1 < end; place++)
        g.pack[place] = g.pack[place + 1];
    g.pack[end - 1] = (PackPlace){ PACK_FREE, 0, 0 };
}

/*
 * @routine C0:7B17 ShopSell
 * WHAT IT DOES: Sells the thing at the top out of the bags. What has no price is refused. The ring stays open unless nothing
 * is left to sell.
 * HOW: Original: the ring of items can open turned by more than it has entries (RingEntryNumber). The entry at the top then
 * stands for an empty place, which is read as item 31, and the shop pays for that as often as it is sold.
 */
static TradeEnd ShopSell(ShopText *why)
{
    enum { ITEM_OF_EMPTY = 31 };
    int row = ring.kind >= RING_HELMETS ? RingGearPlaces(ring.kind).first_place : PACK_ITEMS;
    int place = row + RingEntryNumber();
    int thing = g.pack[place].thing == PACK_FREE ? ITEM_OF_EMPTY : g.pack[place].thing;
    int price = ShopPrice(thing + (row == PACK_ITEMS ? ITEM_CODES : GEAR_CODES));

    if (price == SHOP_NO_PRICE) {
        *why = SHOP_TEXT_NOT_THIS;
        return TRADE_REFUSED;
    }
    ShopTakeSold(row, place);
    MoneyEarn(price);
    if (RingAreBagsEmpty()) {
        ring.stays_open = false;
        return TRADE_SOLD_OUT;
    }
    return TRADE_DONE;
}

/*
 * @routine C0:7C4C ForgeFindWeapon
 * WHAT IT DOES: Finds the kind of the weapon that the entry at the top stands for, passing over those the party lacks.
 */
int ForgeFindWeapon(void)
{
    int left = RingEntryNumber();
    int kind = 0;

    while (g.pack[PACK_WEAPONS + kind].thing == PACK_FREE || left-- != 0)
        kind++;
    return kind;
}

/*
 * @routine C0:7B84 ForgeNoMoney
 * @routine C0:7B89 ForgeNoOrb
 * @routine C0:7B90 ForgeAtTop
 * WHAT IT DOES: The smith's work on the weapon at the top: looks at its level, its orbs and the money, then raises it by a
 * level, also for the hero who holds it, and takes the price.
 */
static TradeEnd raise_weapon(ShopText *why)
{
    enum { TOP_LEVEL = 8 };
    int kind = ForgeFindWeapon();
    PackPlace *place = &g.pack[PACK_WEAPONS + kind];
    u8 *level = &g.event_flags[FLAG_WEAPON_LEVELS + kind];

    if (*level >= TOP_LEVEL) {
        *why = FORGE_TEXT_AT_TOP;
        return TRADE_REFUSED;
    }
    if (*level >= g.event_flags[FLAG_WEAPON_ORBS + kind]) {
        *why = FORGE_TEXT_NO_ORB;
        return TRADE_REFUSED;
    }
    int price = data.forge_prices[place->thing];
    ring.blink = price & 0xFF;          /* as in ShopRingPrice */
    if (MoneyIsShort(price)) {
        *why = FORGE_TEXT_NO_MONEY;
        return TRADE_REFUSED;
    }

    ++*level;
    g.menu_action = ACTION_WEAPONS;
    g.menu_action_who = (u8)ring.hero;
    place->thing++;
    if (place->wearer != 0) {
        Actor *holder = &g.actors[place->wearer - 1];
        holder->first_weapon = (u8)RingWeaponNumber(kind);
        StatusActorUpdate(holder);
    }
    MoneyPay(price);
    return TRADE_DONE;
}

/*
 * @routine C0:7B95 ForgeWeapon
 * WHAT IT DOES: What follows the smith's work: the money is written, he says that it is done, and the ring is made anew and
 * flies in.
 */
static Progress ForgeWeapon(void)
{
    enum { MONEY, SAY, SETTLE };
    static KEEP Step step;

    switch (step_at(&step)) {
    case MONEY:
        if (ShopShowMoney() == WAITING)
            return WAITING;
        ring.text_stays = true;
        step_to(&step, SAY);
        /* fall through */
    case SAY:
        if (ShopShowText(FORGE_TEXT_DONE) == WAITING)
            return WAITING;
        ring.smith_entry = RingEntryNumber();
        RingMakePlain();
        step_to(&step, SETTLE);
        break;
    }
    return RingRunToRest() == WAITING ? WAITING : step_end(&step);
}

/*
 * @routine C0:7AF7 ShopThanks
 * WHAT IT DOES: Ends a trade: the sound of money, the new sum, the shopkeeper's thanks.
 */
static Progress ShopThanks(void)
{
    enum { MONEY, SAY };
    static KEEP Step step;

    if (step_at(&step) == MONEY) {
        if (ShopShowMoney() == WAITING)
            return WAITING;
        step_to(&step, SAY);
    }
    return ShopShowText(SHOP_TEXT_THANKS) == WAITING ? WAITING : step_end(&step);
}

/*
 * @routine C0:7AB5 ShopPress
 * @routine C0:7B0C ShopReturn
 * @routine C0:7B7D ShopRefuse
 * WHAT IT DOES: Acts on the press of the button in a shop: asks, then buys, sells or has a weapon worked on.
 */
Progress ShopPress(void)
{
    enum { BEGIN, ASK, REFUSE, THANK, FORGED };
    static KEEP Step step;
    static KEEP ShopText why;
    bool yes;
    TradeEnd end;

    for (;;) {
        switch (step_at(&step)) {
        case BEGIN:
            RingSoundAccept();
            ring.trading = true;
            step_to(&step, ASK);
            break;

        case ASK:
            if (ShopAsk(&yes) == WAITING)
                return WAITING;
            if (!yes)
                return step_end(&step);
            end = ring.menu == RING_MENU_BUY ? ShopBuy(&why) : ring.menu == RING_MENU_SELL ? ShopSell(&why) : raise_weapon(&why);
            if (end == TRADE_SOLD_OUT)
                return step_end(&step);
            if (end == TRADE_REFUSED)
                RingSoundRefuse();
            step_to(&step, end == TRADE_REFUSED ? REFUSE : ring.menu == RING_MENU_FORGE ? FORGED : THANK);
            break;

        case REFUSE:
            return ShopShowText(why) == WAITING ? WAITING : step_end(&step);
        case THANK:
            return ShopThanks() == WAITING ? WAITING : step_end(&step);
        case FORGED:
            return ForgeWeapon() == WAITING ? WAITING : step_end(&step);
        }
    }
}
