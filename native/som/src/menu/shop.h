/* shop.h: buying, selling and the smith, and what the shopkeeper says. */
#ifndef SOM_MENU_SHOP_H
#define SOM_MENU_SHOP_H

#include "system/flow.h"
#include "system/state.h"

/* data.shop_kinds */
enum { SHOP_KIND_ITEMS, SHOP_KIND_ACCESSORIES, SHOP_KIND_ARMOUR, SHOP_KIND_HELMETS };

/* The shopkeeper's texts, in the order of data.shop_texts. */
typedef enum ShopText {
    SHOP_TEXT_THANKS, SHOP_TEXT_NO_MONEY, SHOP_TEXT_NO_ROOM, SHOP_TEXT_NOT_THIS,
    FORGE_TEXT_DONE, FORGE_TEXT_NO_MONEY, FORGE_TEXT_NO_ORB, FORGE_TEXT_AT_TOP,
    SHOP_TEXT_ASK,
    SHOP_TEXTS
} ShopText;

enum { SHOP_NO_PRICE = 0xFFFF };

/* ---- shop_trade.c ---- */
/* The button that chooses, in a shop: buys, sells or has a weapon forged, with the shopkeeper's question and answers. */
Progress ShopPress(void);
/* Takes the thing out of a place of the bags: those behind it move up. `end` is the place behind the row's last one. */
void PackCloseUp(int place, int end);
/* the kind of the weapon at the top of a ring of weapons, 0 to 7: the kinds the party lacks are not on it */
int ForgeFindWeapon(void);
/* a listed price as it is paid in this shop: twice that of a dear one, two thirds for what is sold */
int ShopPriceForTrade(int listed);

/* ---- shop_talk.c ---- */
/* asks whether the chosen thing is meant, and waits for the answer */
Progress ShopAsk(bool *yes);
/* shows a text and waits for a button */
Progress ShopShowText(ShopText text);

#endif
