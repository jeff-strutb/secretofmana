/* The shop: buying, selling, and the smith's work on weapons. */
#include "som.h"

enum { SHOP_BUY = 1, SHOP_SELL = 2 };
enum { TRADING = 0x40 };                /* bit of $1804 */
/* The pack at $CC00: the items begin at $48, the weapons at $54. */
enum { PACK_ITEMS = 0x48, PACK_WEAPONS = 0x54 };
enum { FREE_SLOT = 0xFF };
enum { GEAR_CODES = 0x7B, ITEM_CODES = 0xBA };          /* a shop's codes for armour and for items */
enum { TOP_WEAPON_LEVEL = 8 };
enum { NO_PRICE = 0xFFFF };
enum { DOUBLE_PRICES = 0x99 };

/*
 * @routine C0:7AB5 ShopPress
 * WHAT IT DOES: Acts on the press of the button in a shop: buys, sells or has a weapon worked on.
 * HOW: The sound, then through the table at C0:7ACB by the kind of shop.
 * WAITS: while the shopkeeper's texts are shown.
 * Entry: nothing. Exit: what the trade leaves.
 */
struct r_a16_y8 ShopPress(void)
{
    RingSoundAccept();
    set8(ring_end_flags, TRADING);
    return ShopTradeTable((u8)((rd8(ring_menu_kind) - 1) << 1));
}

/*
 * @routine C0:7AD1 ShopBuy
 * WHAT IT DOES: Buys the chosen thing: asks, looks at the money and at the room in the pack, takes the
 * price.
 * HOW: The shop's list in D8 has a code for each entry.
 * WAITS: while the texts are shown and for the answer.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ShopBuy(void)
{
    struct r_a16_y16_z answer = ShopAsk();
    if (!answer.z) {
        ShopReturn();
        return (struct r_a16_y8){ answer.a, LO(answer.y) };
    }
    u16 entry = rd16(ring_entry) & 0xFF;
    entry = (u16)(entry + rd16(ring_goods));
    u8 code = LO(rd16(ring_data_bank + entry));
    struct r_x16_y16 price = ShopCheckPrice(code);
    if (price.x != 0) {
        return ShopNoMoney(price.y);
    }
    struct r_y16_z packed = ShopPackBought(code);
    if (!packed.z) {
        return ShopNoRoom(packed.y);
    }
    MoneyPay();
    return ShopThanks(packed.y);
}

/*
 * @routine C0:7AF7 ShopThanks
 * WHAT IT DOES: Ends a trade: the sound of money, the new sum, the shopkeeper's thanks.
 * HOW: The text lies at D9:FE20.
 * WAITS: while the text is shown.
 * Entry: a value for the text routines. Exit: what they leave.
 */
struct r_a16_y8 ShopThanks(u16 y)
{
    struct r_a16_y16 said = ShopShowText(0xFE20, ShopShowMoney(y));
    return (struct r_a16_y8){ said.a, LO(said.y) };
}

/* The rest of the sound of money, the same for both widths. */
static u16 show_money(u16 y)
{
    y = ShopRingWriteMoney(y).y;
    y = ShopRingWriteMoney(y).y;
    ShopReturn();
    return y;
}

/*
 * @routine C0:7B00 ShopShowMoney
 * WHAT IT DOES: Plays the sound of a trade and writes the sum of money anew.
 * HOW: The same text is written twice. The other width does the same.
 * WAITS: while it is written.
 * Entry: a value for the text routines. Exit: what they leave of it.
 */
u16 ShopShowMoney(u16 y)
{
    ShopRingSoundTrade();
    return show_money(y);
}

u16 ShopShowMoney_a16(u16 y)
{
    ShopRingSoundTrade_a16();
    return show_money(y);
}

/*
 * @routine C0:7B0C ShopReturn
 * WHAT IT DOES: Nothing.
 * HOW: The return that several routines share.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ShopReturn(void)
{
}

/*
 * @routine C0:7B0D ShopNoMoney
 * WHAT IT DOES: The shopkeeper says that the money is not enough.
 * HOW: Its text, by the way of all refusals.
 * WAITS: while the text is shown.
 * Entry: a value for the text routines. Exit: what they leave.
 */
struct r_a16_y8 ShopNoMoney(u16 y)
{
    return ShopRefuse_a16(VER(0xFE2D, 0xFE2B), y);
}

/*
 * @routine C0:7B12 ShopNoRoom
 * WHAT IT DOES: The shopkeeper says that the pack has no room for more.
 * HOW: Its text, by the way of all refusals.
 * WAITS: while the text is shown.
 * Entry: a value for the text routines. Exit: what they leave.
 */
struct r_a16_y8 ShopNoRoom(u16 y)
{
    return ShopRefuse_a16(VER(0xFE49, 0xFE39), y);
}

/*
 * @routine C0:7B17 ShopSell
 * WHAT IT DOES: Sells the chosen thing out of the pack: asks, takes it out, pays.
 * HOW: The slot's byte becomes the shop's code for the thing, armour from $7B, items from $BA. What has no
 * price is refused. The ring stays open unless nothing is left to sell.
 * WAITS: while the texts are shown and for the answer.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ShopSell(void)
{
    struct r_a16_y16_z answer = ShopAsk();
    if (!answer.z) {
        ShopReturn();
        return (struct r_a16_y8){ answer.a, LO(answer.y) };
    }

    struct r_a16_x16_y16 kind = RingGearPlaces();
    u16 part = kind.x == PACK_WEAPONS ? PACK_ITEMS : kind.x;
    wr16(ring_opener_record, part);
    wr16(swap_first_record, kind.y);
    u16 slot = (u16)(RingEntryNumber() + part);
    wr16(ring_owner_record, slot);
    u8 code = (u8)((rd8(names_and_pack + slot) & 0x3F) + GEAR_CODES);
    if (slot >= PACK_ITEMS) {
        code = (u8)((rd8(names_and_pack + slot) & 0x1F) + ITEM_CODES);
    }

    struct r_a16_y16 price = ShopPrice(code);
    u16 y = price.y;
    if (price.a != NO_PRICE) {
        struct r_y16_z taken = ShopTakeSold();
        y = taken.y;
        if (taken.z) {
            u16 rest = MoneyEarn();
            struct r_x8_y16_z left = RingAreBagsEmpty(0, LO(y));
            if (!left.z) {
                return ShopThanks(left.y);
            }
            wr8(ring_stays_open, 0);
            return (struct r_a16_y8){ W(HI(rest), 0), LO(left.y) };
        }
    }
    return ShopRefuse_a16(VER(0xFE65, 0xFE4A), y);
}

/*
 * @routine C0:7B7D ShopRefuse
 * WHAT IT DOES: Refuses a trade: the sound for it and a text.
 * HOW: The sound, then the shopkeeper speaks. The other width does the same.
 * WAITS: while the text is shown.
 * Entry: the text's address in D9, a value for the text routines. Exit: what they leave.
 */
struct r_a16_y8 ShopRefuse(u16 text, u16 y)
{
    RingSoundRefuse();
    struct r_a16_y16 said = ShopSay(text, y);
    return (struct r_a16_y8){ said.a, LO(said.y) };
}

struct r_a16_y8 ShopRefuse_a16(u16 text, u16 y)
{
    RingSoundRefuse_a16();
    struct r_a16_y16 said = ShopSay(text, y);
    return (struct r_a16_y8){ said.a, LO(said.y) };
}

/*
 * @routine C0:7B81 ShopSay
 * WHAT IT DOES: Lets the shopkeeper speak.
 * HOW: A jump to the routine that shows a text and waits.
 * WAITS: while the text is shown.
 * Entry: the text's address in D9, a value for the text routines. Exit: what they leave.
 */
struct r_a16_y16 ShopSay(u16 text, u16 y)
{
    return ShopShowText(text, y);
}

/*
 * @routine C0:7B84 ForgeNoMoney
 * WHAT IT DOES: The smith says that the money is not enough.
 * HOW: Its text, by the way of all refusals.
 * WAITS: while the text is shown.
 * Entry: a value for the text routines. Exit: what they leave.
 */
struct r_a16_y8 ForgeNoMoney(u16 y)
{
    return ShopRefuse_a16(VER(0xFE96, 0xFE6C), y);
}

/*
 * @routine C0:7B89 ForgeNoOrb
 * WHAT IT DOES: The smith says that the weapon cannot be raised now, since its level is as high as its
 * orbs allow.
 * HOW: Its text, by the way of all refusals.
 * WAITS: while the text is shown.
 * Entry: a value for the text routines. Exit: what they leave.
 */
struct r_a16_y8 ForgeNoOrb(u16 y)
{
    return ShopRefuse_a16(VER(0xFEB5, 0xFE78), y);
}

/*
 * @routine C0:7B90 ForgeAtTop
 * WHAT IT DOES: The smith says that the weapon is as good as it can be.
 * HOW: Its text, by the way of all refusals.
 * WAITS: while the text is shown.
 * Entry: a value for the text routines. Exit: what they leave.
 */
struct r_a16_y8 ForgeAtTop(u16 y)
{
    return ShopRefuse(VER(0xFED1, 0xFE8C), y);
}

/* A weapon that somebody carries: its new code goes into the wearer's record. */
static u16 renew_carried(u16 mark, u16 slot)
{
    u8 place = LO(slot - PACK_WEAPONS);
    wr16(ring_spell, RingWeaponNumber(place));
    u16 record = (u16)((((mark << 2) - 0x0100) & 0x0300) << 1);
    wr8(actor_first_weapon + record, rd8(ring_spell));
    return StatusDoorActorUpdate(record, (u16)(slot - PACK_WEAPONS)).y;
}

/*
 * @routine C0:7B95 ForgeWeapon
 * WHAT IT DOES: Has the smith raise the chosen weapon by a level: asks, looks at its level, its orbs and
 * the money, then does it and opens the ring again.
 * HOW: Levels are bytes at $CFB0, orbs at $CFB8. The price is in the list at D8 whose address is at
 * D8:FB82, by the weapon's code. The code in the pack goes up by one; if somebody carries the weapon, the
 * code in that record too. Action 2 at $19F0 tells the game.
 * WAITS: while the texts are shown, for the answer, and while the ring opens.
 * Entry: nothing. Exit: what the last routine leaves.
 */
struct r_a16_y8 ForgeWeapon(void)
{
    struct r_a16_y16_z answer = ShopAsk();
    if (!answer.z) {
        return (struct r_a16_y8){ answer.a, LO(answer.y) };
    }
    struct r_x8_y8 weapon = ForgeFindWeapon();
    u16 y = weapon.y;
    u8 level = rd8(weapon_levels + weapon.x);
    if (level >= TOP_WEAPON_LEVEL) {
        return ForgeAtTop(y);
    }
    if (level >= rd8(weapon_orbs + weapon.x)) {
        return ForgeNoOrb(y);
    }
    u16 at = (u16)((rd16(target_kind) & 0xFF) << 1);
    at = (u16)(at + rd16(forge_prices_pointer));
    u16 price = rd16(ring_data_bank + at);
    wr16(ring_scratch, price);
    if (MoneyIsShort(price) != 0) {
        return ForgeNoMoney(y);
    }

    inc8(weapon_levels + rd8(spell_cost));
    wr8(menu_action, 2);
    wr8(menu_action_who, rd8(ring_character));
    u16 slot = rd16(ring_owner_record);
    u8 mark = inc8(names_and_pack + slot) & 0xC0;
    if (mark != 0) {
        y = renew_carried(mark, slot);
    }
    MoneyPay();
    y = ShopShowMoney_a16(y);
    set8(ring_end_flags, 0x80);
    (void)ShopShowText(VER(0xFE7E, 0xFE59), y);
    wr8(ring_element, RingEntryNumber());
    struct r_a16_y16 opened = RingMakePlain();
    struct r_a16_x8_y16 settled = RingRunToRest(opened.a, opened.y);
    return (struct r_a16_y8){ settled.a, LO(settled.y) };
}

/*
 * @routine C0:7C4C ForgeFindWeapon
 * WHAT IT DOES: Finds the weapon that the chosen entry of the ring stands for.
 * HOW: Counts through the weapons' slots in the pack, passing over the free ones. The slot goes to $183E,
 * the weapon's code to $1842 and its place among the weapons to $1843.
 * WAITS: no.
 * Entry: nothing. Exit: the place among the weapons; $FF.
 */
struct r_x8_y8 ForgeFindWeapon(void)
{
    int left = RingEntryNumber();
    u16 slot = PACK_WEAPONS;
    u8 weapon;

    for (;;) {
        weapon = rd8(names_and_pack + slot);
        if (weapon != FREE_SLOT) {
            if (left == 0) {
                break;
            }
            left--;
        }
        slot++;
    }
    wr16(ring_owner_record, slot);
    wr8(target_kind, weapon & 0x3F);
    u8 place = (u8)(slot - PACK_WEAPONS);
    wr8(spell_cost, place);
    return (struct r_x8_y8){ place, 0xFF };
}

/*
 * @routine C0:7C7B ShopCheckPrice
 * WHAT IT DOES: Looks up what a thing costs and whether the money is enough.
 * HOW: The two one after the other; the price stays in $1822.
 * WAITS: no.
 * Entry: the shop's code for the thing. Exit: 1 if the money is not enough, else 0; the price as it was
 * looked up.
 */
struct r_x16_y16 ShopCheckPrice(u8 code)
{
    struct r_a16_y16 price = ShopPrice(code);
    return (struct r_x16_y16){ MoneyIsShort(price.a), price.y };
}

/*
 * @routine C0:7C86 MoneyIsShort
 * WHAT IT DOES: Tells whether the money is not enough for a price.
 * HOW: The money is a number of 24 bits at $CC6A. The lower part is taken first; if it is short and the
 * upper byte is 0, the money is.
 * WAITS: no.
 * Entry: the price. Exit: 1 if it is not enough, else 0.
 */
u16 MoneyIsShort(u16 price)
{
    if (rd16(party_money) >= price) {
        return 0;
    }
    return rd8(party_money + 2) == 0 ? 1 : 0;
}

/*
 * @routine C0:7CA5 ShopPrice
 * WHAT IT DOES: Looks up the price of a thing, and makes it the one for this trade.
 * HOW: The table at D8:FB84 has six bytes for each kind of thing: its first code and, at 4, the address of
 * the kind's prices, words in D8; the kinds stand from the highest code down.
 * WAITS: no.
 * Entry: the shop's code for the thing. Exit: the price for this trade, the price as it was looked up or
 * what was left over by the division.
 */
struct r_a16_y16 ShopPrice(u8 code)
{
    u16 kind = VER(0xFB84, 0x7E04);

    while (code < rd16(ring_data_bank + kind)) {
        kind += 6;
    }
    u16 at = (u16)((code - rd16(ring_data_bank + kind)) << 1);
    at = (u16)(at + rd16(ring_data_bank + 4 + kind));
    return ShopPriceForTrade(rd16(ring_data_bank + at));
}

/*
 * @routine C0:7CD4 ShopPriceForTrade
 * WHAT IT DOES: Makes the listed price the one that is paid.
 * HOW: Buying costs the listed price, or twice that when $185B is $99. For something sold the shop gives
 * two thirds, rounded down to an even sum. $FFFF, no price, stays as it is, and so do the smith's.
 * WAITS: no.
 * Entry: the listed price. Exit: the price for this trade, also in $1822; the listed one, or what was left
 * over by the division.
 */
struct r_a16_y16 ShopPriceForTrade(u16 listed)
{
    u16 left = listed;

    wr16(ring_scratch, listed);
    if (listed != NO_PRICE) {
        u8 shop = rd8(ring_menu_kind);
        if (shop == SHOP_BUY) {
            if (rd8(shop_price_code) == DOUBLE_PRICES) {
                wr16(ring_scratch, (u16)(rd16(ring_scratch) << 1));
            }
        } else if (shop == SHOP_SELL) {
            left = RingDivide(3, listed).y;
            wr16(ring_scratch, (u16)(rd16(RDDIVL) << 1));
        }
    }
    return (struct r_a16_y16){ rd16(ring_scratch), left };
}

/*
 * @routine C0:7D0D MoneyPay
 * WHAT IT DOES: Takes the price in $1822 from the money.
 * HOW: The lower 16 bits, then the upper byte if something was borrowed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MoneyPay(void)
{
    u16 price = rd16(ring_scratch);
    u16 money = rd16(party_money);

    wr16(party_money, (u16)(money - price));
    if (money < price) {
        wr8(party_money + 2, (u8)(rd8(party_money + 2) - 1));
    }
}

/*
 * @routine C0:7D34 MoneyEarn
 * WHAT IT DOES: Adds the price in $1822 to the money, up to 9,999,999.
 * HOW: The lower 16 bits, then the upper byte if there was a carry; then it is cut at $98967F.
 * WAITS: no.
 * Entry: nothing. Exit: the price.
 */
u16 MoneyEarn(void)
{
    enum { MOST_LOW = 0x967F, MOST_HIGH = 0x98 };

    u16 price = rd16(ring_scratch);
    u16 money = (u16)(rd16(party_money) + price);

    wr16(party_money, money);
    if (money < price) {
        wr8(party_money + 2, (u8)(rd8(party_money + 2) + 1));
    }
    u8 high = rd8(party_money + 2);
    if (high > MOST_HIGH || (high == MOST_HIGH && rd16(party_money) >= MOST_LOW)) {
        wr8(party_money + 2, MOST_HIGH);
        wr16(party_money, MOST_LOW);
    }
    return price;
}

/*
 * @routine C0:7D83 ShopPackBought
 * WHAT IT DOES: Puts a bought thing into the pack.
 * HOW: The shop's code becomes the one of the routine that gives things: armour from 0, items from $40.
 * That one leaves in $CF0F whether there was no room; it is cleared for the next time.
 * WAITS: no.
 * Entry: the shop's code. Exit: what the giving leaves; `z` if there was room.
 */
struct r_y16_z ShopPackBought(u8 code)
{
    enum { KINDS_OF_GEAR = ITEM_CODES - GEAR_CODES, FIRST_ITEM = 0x40 };

    u16 thing = (u16)(code - GEAR_CODES);
    if (thing >= KINDS_OF_GEAR) {
        thing = (u16)(thing - KINDS_OF_GEAR + FIRST_ITEM);
    }
    u16 given = RingDoorDirectAction(LO(thing));
    u8 no_room = rd8(pack_or_money_refusal);
    wr8(pack_or_money_refusal, 0);
    return (struct r_y16_z){ given, no_room == 0 };
}

/*
 * @routine C0:7DB1 ShopTakeSold
 * WHAT IT DOES: Takes a sold thing out of the pack, and off whoever wears it.
 * HOW: An item's count goes down by one, and nothing more if some are left. Armour with a wearer's mark
 * becomes $15 (nothing) in that character's record. Then the slot is closed up by those behind it, eleven
 * slots for armour, twelve for items.
 * Original: whether something is left is told from the upper four bits, one more than the count has, so
 * that the last one of an item numbered 16 or more would stay with a count of 0. Every kind of armour gets
 * $15, which is right only for body armour.
 * WAITS: no.
 * Entry: nothing. Exit: how many slots; `z`, always.
 */
struct r_y16_z ShopTakeSold(void)
{
    enum { NOTHING_WORN = 0x15 };

    u16 slots = 11;
    u16 slot = rd16(ring_owner_record);
    u8 thing = LO(rd16(names_and_pack + slot));

    if (slot >= PACK_ITEMS) {
        thing = (u8)(thing - 0x20);
        wr8(names_and_pack + slot, thing);
        if ((thing & 0xF0) != 0) {
            return (struct r_y16_z){ slots, PackTaken() };
        }
        slots = 12;
    } else if ((thing & 0xC0) != 0) {
        u16 record = (u16)(((thing - 0x40) & 0xC0) << 3);
        record = (u16)(record + rd16(swap_first_record));
        wr8(member_kind + record, NOTHING_WORN);
        StatusDoorActorUpdate_a16(record & 0x0600);
    }
    clear8(ring_end_flags, TRADING);
    wr16(swap_second_record, (u16)(slots + rd16(ring_opener_record)));
    return (struct r_y16_z){ slots, PackCloseUp_a16x16(slot) };
}

/*
 * @routine C0:7E12 PackCloseUp
 * WHAT IT DOES: Closes the gap where a thing was taken from the pack.
 * HOW: Every byte behind the slot moves one down until the end in $1851, where a free slot is left. The
 * other width counts and compares with 16 bits.
 * WAITS: no.
 * Entry: the slot. Exit: true, always.
 */
bool PackCloseUp(u8 slot)
{
    for (;;) {
        slot++;
        u8 thing = rd8(names_and_pack + slot);
        if (slot == rd8(swap_second_record)) {
            break;
        }
        wr8(names_and_pack_from_one + slot, thing);
    }
    wr8(names_and_pack_from_one + slot, FREE_SLOT);
    return PackTaken();
}

bool PackCloseUp_a16x16(u16 slot)
{
    for (;;) {
        slot++;
        u8 thing = rd8(names_and_pack + slot);
        if (slot == rd16(swap_second_record)) {
            break;
        }
        wr8(names_and_pack_from_one + slot, thing);
    }
    wr8(names_and_pack_from_one + slot, FREE_SLOT);
    return PackTaken();
}

/*
 * @routine C0:7E2A PackTaken
 * WHAT IT DOES: Says that a thing was taken from the pack.
 * HOW: Gives 0.
 * WAITS: no.
 * Entry: nothing. Exit: true, always.
 */
bool PackTaken(void)
{
    return true;
}
