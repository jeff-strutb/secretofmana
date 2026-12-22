/* What the ring's caption shows in a shop: the price, the weapon's level at the smith's, and who can
   wear the armor that is for sale. */
#include "som.h"

enum { SHOP_BUY = 1, SHOP_SELL = 2, SHOP_SMITH = 3 };
enum { ALL_DIGITS = 0x10 };                 /* bit of $1802: zeros in front are written too */
enum { CANNOT_CHOOSE = 0x4000 };            /* bit of an entry's word at $18A0 */
enum { NO_PRICE = 0xFFFF };
/* Where the caption's text goes on behind the name. */
enum { NUMBER_TEXT = 0x19D6, PRICE_AFTER_LEVEL = 0x19DC };
/* The table at D8:FB84 has six bytes for each kind of thing. */
enum { KIND_ACCESSORIES = 6, KIND_BODY = 12, KIND_HELMETS = 18, KIND_ITEMS = 0, KIND_SIZE = 6 };
enum { RING_HELMETS = 4, RING_BODY = 5, RING_ACCESSORIES = 6 };
/* Where each kind begins in the pack at $CC00. */
enum { PACK_HELMETS = 0x24, PACK_BODY = 0x30, PACK_ACCESSORIES = 0x3C, PACK_ITEMS = 0x48 };

/*
 * @routine D0:D822 ShopRingWritePrice
 * WHAT IT DOES: Puts the price of the chosen thing into the caption; at the smith's the weapon's level
 * after the work comes before it.
 * HOW: An entry that cannot be worked on gets signs in place of the level. A thing without a price gets no
 * number. A sign for the money follows the price, in Japanese not at the smith's.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopRingWritePrice(void)
{
    u16 to = NUMBER_TEXT;

    wr16(ring_caption + 4, VER(0x1559, 0x095C));
    if (rd8(ring_menu_kind) == SHOP_SMITH) {
        wr16(ring_caption + 4, VER(0x1059, 0x085C));
        wr16(ring_caption + 6, VER(0x00D0, 0xFF68));
#if JP
        wr16(ring_caption + 8, 0x8585);
#else
        wr16(ring_caption + 7, 0xBFBF);
        wr16(ring_caption + 9, 0xBFBF);
#endif
        u16 entry = (u16)((rd16(ring_entry) & 0xFF) << 1);
        if (!(rd16(ring_entry_marks + entry) & CANNOT_CHOOSE)) {
            (void)ForgeFindWeapon();
            u8 level = (u8)(rd8(target_kind) + 1);
#if JP
            wr16(ring_caption + 8, W(level | 0x80, 0x60));
#else
            wr8(ring_caption + 7, (u8)(level + 0xB5));
            wr16(ring_caption + 8, 0x8080);
#endif
        }
        wr16(ring_caption + 10, VER(0x1559, 0x0B5C));
        to = PRICE_AFTER_LEVEL;
    }

    wr16(DP(at_pointer, to), 0);
    u16 price = ShopRingPrice();
    if (price == NO_PRICE) {
        return;
    }
    to = ShopRingWriteNumber(price, to);
#if JP
    if ((rd16(ring_menu_kind) & 0xFF) == SHOP_SMITH) {
        wr16(DP(at_pointer, to), 0);
        return;
    }
#endif
    wr16(DP(at_pointer, to), VER(0xAAA1, 0xB261));
    wr16(DP(at_pointer + 2, to), VER(0x0000, 0x0091));
}

/*
 * @routine D0:D89E ShopRingWriteNumber
 * WHAT IT DOES: Writes a number of five digits, with blanks for the zeros in front.
 * HOW: Digit by digit from ten thousands down. The last digit is written the same way, so that a 0 would
 * be blank altogether.
 * WAITS: no.
 * Entry: the number, where it goes. Exit: behind it.
 */
u16 ShopRingWriteNumber(u16 number, u16 to)
{
    struct r_x16_y16 next = { to, number };

    clear8(ring_flags, ALL_DIGITS);
    next = ShopRingWriteDigitOf(10000, next.x, next.y);
    next = ShopRingWriteDigitOf(1000, next.x, next.y);
    next = ShopRingWriteDigitOf(100, next.x, next.y);
    next = ShopRingWriteDigitOf(10, next.x, next.y);
    return RingWriteDigit(LO(next.y), next.x);
}

/*
 * @routine D0:D8C6 ShopRingWriteDigitOf
 * WHAT IT DOES: Writes how often a unit goes into a number, as one digit.
 * HOW: The original takes the unit away until nothing is left to take.
 * WAITS: no.
 * Entry: the unit, where the digit goes, the number. Exit: where the next one goes, what is left.
 */
struct r_x16_y16 ShopRingWriteDigitOf(u16 unit, u16 to, u16 number)
{
    u16 digit = 0;
    while (number >= unit) {
        number = (u16)(number - unit);
        digit++;
    }
    to = RingWriteDigit(LO(digit), to);
    return (struct r_x16_y16){ to, number };
}

/*
 * @routine D0:D8DE ShopRingPrice
 * WHAT IT DOES: Finds the price of the chosen thing.
 * HOW: Keeps the registers around the routine that does it.
 * WAITS: no.
 * Entry: nothing. Exit: the price, $FFFF for none.
 */
u16 ShopRingPrice(void)
{
    return ShopRingLookUpPrice();
}

/*
 * @routine D0:D8E8 ShopRingLookUpPrice
 * WHAT IT DOES: Finds the price of the chosen thing, and for armor on sale marks who can wear it.
 * HOW: At the smith's the price is by the weapon's level. Else each kind of thing has six bytes at
 * D8:FB84: the first of the shops' codes, the number that one has in the pack, and where its prices
 * are. Buying finds the kind by the code, selling by the open ring. The price is then put right for the
 * kind of shop.
 * WAITS: no.
 * Entry: nothing. Exit: the price, $FFFF for none.
 */
u16 ShopRingLookUpPrice(void)
{
    u16 kind;
    u16 thing;
    u8 shop = rd8(ring_menu_kind);

    if (shop == SHOP_BUY) {
        u16 goods = rd8(ring_entry);
        goods = (u16)(goods + rd16(ring_goods));
        u16 code = rd16(ring_data_bank + goods) & 0xFF;
        RingHideMarks();
        kind = 0;
        u16 first = rd16(shop_kind_code + kind);
        while (first > code) {
            kind += KIND_SIZE;
            first = rd16(shop_kind_code + kind);
        }
        thing = (u16)(code - first);
        u16 number = (u16)(thing + rd16(shop_kind_number + kind));
        ShopMarkWearers(LO(number), LO(kind));
    } else if (shop == SHOP_SELL) {
        u8 ring = rd8(ring_kind);
        u16 slot;
        if (ring == RING_HELMETS) {
            slot = PACK_HELMETS;
            kind = KIND_HELMETS;
        } else if (ring == RING_BODY) {
            slot = PACK_BODY;
            kind = KIND_BODY;
        } else if (ring == RING_ACCESSORIES) {
            slot = PACK_ACCESSORIES;
            kind = KIND_ACCESSORIES;
        } else {
            slot = PACK_ITEMS;
            kind = KIND_ITEMS;
        }
        slot = (u16)(slot + RingEntryNumber());
        thing = rd16(names_and_pack + slot) & 0x3F;
        if (kind == KIND_ITEMS) {
            thing &= 0x1F;
        } else {
            thing = (u16)(thing - rd16(shop_kind_number + kind));
        }
    } else {
        (void)ForgeFindWeapon();
        u16 level = rd8(target_kind);
        u16 place = (u16)((level << 1) + rd16(forge_prices_pointer));
        return rd16(ring_data_bank + place);
    }

    u16 prices = rd16(shop_kind_prices + kind);
    prices = (u16)(prices + (thing << 1));
    return ShopPriceForTrade(rd16(ring_data_bank + prices)).a;
}

/*
 * @routine D0:D9F6 ShopMarkWearers
 * WHAT IT DOES: Marks the characters who can wear the armor on sale.
 * HOW: Three sprites in a row about the ring's middle, one for each character; bits 6, 5 and 4 of what the
 * armor's table tells are the boy, the girl and the sprite child. Items have no wearers.
 * WAITS: no.
 * Entry: the armor's code, the place of its kind in the table of kinds. Exit: nothing.
 */
void ShopMarkWearers(u8 armor, u8 kind)
{
    if (kind < KIND_SIZE) {
        return;
    }
    u16 wearers = GearFlags(armor);
    u8 line = (u8)(rd8(ring_middle_y) - 2);
    u8 column = (u8)(rd8(ring_middle_x) - 12);
    wr16(ring_scratch_word, W(line, column));

    u16 sprite = PTR(ring_mark_sprite_boy);
    sprite = ShopMarkWearer(0xE000, sprite, !(wearers & 0x40));
    sprite = ShopMarkWearer(0xE200, sprite, !(wearers & 0x20));
    (void)ShopMarkWearer(0xE400, sprite, !(wearers & 0x10));
}

/*
 * @routine D0:DA3D ShopMarkWearer
 * WHAT IT DOES: Shows the mark of one character who can wear the armor.
 * HOW: Only for a character in play (state 1). The place for the next one is ten dots to the right, also
 * when nothing was shown.
 * WAITS: no.
 * Entry: the character's record, his sprite, whether he cannot wear it. Exit: the next sprite.
 */
u16 ShopMarkWearer(u16 record, u16 sprite, bool cannot)
{
    if (!cannot && (rd16(at_pointer + record) & 0xFF) == 1) {
        wr16(at_pointer + sprite, rd16(ring_scratch_word));
    }
    wr16(ring_scratch_word, (u16)(rd16(ring_scratch_word) + 10));
    return (u16)(sprite + 4);
}
