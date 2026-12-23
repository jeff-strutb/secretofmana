/* shop_price_text.c: what the ring's caption shows in a shop: the price, the weapon's level at the smith's, and who can
   wear the armour that is for sale. */
#include "menu/ring_look.h"

#include "data/data.h"
#include "menu/ring.h"
#include "menu/ring_exchange.h"
#include "menu/ring_open.h"
#include "menu/shop.h"
#include "menu/text.h"
#include "system/language.h"

/*
 * @routine D0:D9F6 ShopMarkWearers
 * @routine D0:DA3D ShopMarkWearer
 * WHAT IT DOES: Marks the heroes who can wear the armour on sale: three marks in a row about the ring's middle. Who is not
 * in play gets none, but his place stays free.
 */
static void ShopMarkWearers(int armour)
{
    enum { WEARER_BOY = 0x80, IN_PLAY = 1 };

    for (int hero = 0; hero < HEROES; hero++) {
        if ((data.armour_data[armour].wearers & WEARER_BOY >> hero) && g.actors[hero].state == IN_PLAY) {
            Sprite *mark = &g.sprites[RING_MARK_SPRITES + hero];
            mark->x = ring.middle_x - 12 + hero * 10;
            mark->y = ring.middle_y - 2;
        }
    }
}

/* What the thing at the top costs when the party buys. */
static int price_of_goods(void)
{
    int code = ring.goods[ring.entry];
    int kind = SHOP_KIND_ITEMS;

    RingHideMarks();
    while (data.shop_kinds[kind].first_code > code)
        kind++;
    int thing = code - data.shop_kinds[kind].first_code;
    if (kind != SHOP_KIND_ITEMS)
        ShopMarkWearers(data.shop_kinds[kind].first_number + thing);
    return ShopPriceForTrade(data.thing_prices[data.shop_kinds[kind].first_price + thing]);
}

/* What the shop gives for the thing at the top. */
static int price_of_own(void)
{
    int kind = SHOP_KIND_ITEMS, place = PACK_ITEMS;

    if (ring.kind == RING_HELMETS) {
        kind = SHOP_KIND_HELMETS;
        place = PACK_HELMETS;
    } else if (ring.kind == RING_ARMOUR) {
        kind = SHOP_KIND_ARMOUR;
        place = PACK_ARMOUR;
    } else if (ring.kind == RING_ACCESSORIES) {
        kind = SHOP_KIND_ACCESSORIES;
        place = PACK_ACCESSORIES;
    }
    int thing = g.pack[place + RingEntryNumber()].thing - data.shop_kinds[kind].first_number;
    return ShopPriceForTrade(data.thing_prices[data.shop_kinds[kind].first_price + thing]);
}

/*
 * @routine D0:D8DE ShopRingPrice
 * @routine D0:D8E8 ShopRingLookUpPrice
 * WHAT IT DOES: Finds the price of the thing at the top, SHOP_NO_PRICE for none, and marks who can wear it when it is on sale.
 */
static int ShopRingPrice(void)
{
    if (ring.menu == RING_MENU_FORGE)
        return data.forge_prices[g.pack[PACK_WEAPONS + ForgeFindWeapon()].thing];
    int price = ring.menu == RING_MENU_BUY ? price_of_goods() : price_of_own();
    ring.blink = price & 0xFF;          /* the original counts the blinking in the same place: when the shopkeeper asks, the
                                           thing mostly vanishes for a frame at once */
    return price;
}

/*
 * @routine D0:D89E ShopRingWriteNumber
 * @routine D0:D8C6 ShopRingWriteDigitOf
 * WHAT IT DOES: Writes a number of five digits, with blanks for the zeros in front. A 0 would be blank altogether.
 */
static u8 *ShopRingWriteNumber(u8 *to, int number)
{
    bool started = false;

    for (int unit = 10000; unit != 0; unit /= 10)
        to = RingWriteDigit(to, number / unit % 10, &started);
    return to;
}

/* At the smith's: the level the weapon will have after the work, or signs for one that cannot be worked on. */
static u8 *write_level(u8 *to)
{
    bool refused = ring.list[ring.entry].refused;
    int level = g.pack[PACK_WEAPONS + ForgeFindWeapon()].thing + 1;

    if (japanese) {
        *to++ = TEXT_COLUMN;
        *to++ = 0x08;
        *to++ = 0x68;
        *to++ = 0xFF;
        *to++ = refused ? 0x85 : 0x60;
        *to++ = (u8)(refused ? 0x85 : level | 0x80);
        return to;
    }
    *to++ = TEXT_COLUMN_WIDE;
    *to++ = 0x10;
    *to++ = 0xD0;
    *to++ = (u8)(refused ? 0xBF : level + 0xB5);
    *to++ = refused ? 0xBF : 0x80;
    *to++ = refused ? 0xBF : 0x80;
    return to;
}

/*
 * @routine D0:D822 ShopRingWritePrice
 * WHAT IT DOES: Writes the price of the thing at the top into the caption; at the smith's the weapon's level after the work
 * comes before it. The sign for the money follows, in SD2 not at the smith's.
 */
void ShopRingWritePrice(u8 *to)
{
    bool smith = ring.menu == RING_MENU_FORGE;

    if (smith)
        to = write_level(to);
    *to++ = japanese ? TEXT_COLUMN : TEXT_COLUMN_WIDE;
    *to++ = japanese ? (smith ? 0x0B : 0x09) : 0x15;

    int price = ShopRingPrice();
    if (price != SHOP_NO_PRICE) {
        to = ShopRingWriteNumber(to, price);
        if (!japanese) {
            *to++ = 0xA1;
            *to++ = 0xAA;
        } else if (!smith) {
            *to++ = 0x61;
            *to++ = 0xB2;
            *to++ = 0x91;
        }
    }
    *to = 0;
}
