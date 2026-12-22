/* ring_look.c: what the shops of the ring menus sell and say: the sets SHOP_GOODS and SHOP_TEXTS, and the tables shop_goods, shop_kinds
   and shop_texts. */
#include "convert.h"

enum {
    END = 0xFF,                                 /* behind the last code of a shop's list */
    RING_ENTRIES = 12,                          /* a ring has no more, so a longer list is not read on */
    PRICES = 75, TEXT_END = 0
};

/* The shopkeeper's texts in bank D9 for US and JP, in the order of enum ShopText (src/menu/shop.h); the end of the last behind. */
static const Place text_places[][2] = {
    { 0xD9FE20, 0xD9FE20 }, { 0xD9FE2D, 0xD9FE2B }, { 0xD9FE49, 0xD9FE39 }, { 0xD9FE65, 0xD9FE4A }, { 0xD9FE7E, 0xD9FE59 },
    { 0xD9FE96, 0xD9FE6C }, { 0xD9FEB5, 0xD9FE78 }, { 0xD9FED1, 0xD9FE8C }, { 0xD9FEEC, 0xD9FE9F }, { 0xD9FEF4, 0xD9FEAC },
};

static void goods_list(const Source *rom, Part *s, Place at)
{
    int count = 0;

    while (count < RING_ENTRIES && u8_at(rom, at + count) != END)
        count++;
    plain(s, at, count + (count < RING_ENTRIES));
}

/* 16 links, then the lists they lead to, then the smith's prices. */
static void goods(const Source *rom)
{
    const Place links = VER(0xD8FC32, 0xCA7EB2), first = VER(0xD8FC52, 0xCA7ED2), end = VER(0xD8FCFB, 0xCA7F7B);
    Part *table = out_table("shop_goods", 0);

    set_stretch(out_set("SHOP_GOODS", goods_list), first, end);
    for (int i = 0; i < table_count(table); i++) {
        Place to = near_to(links, u16_at(rom, links + 2 * i));

        if (to < first || to >= end)
            stop("%06llX: the goods of shop %d are at %06llX", (unsigned long long)links + 2 * i, i, (unsigned long long)to);
        add_link(table, to, "SHOP_GOODS");
    }
}

/* Records of three words: the first of the shops' codes, the number that one has in the bags, and the place of the kind's
   prices, which becomes an index of thing_prices. */
static void kinds(const Source *rom)
{
    const Place prices = VER(0xD8FB9C, 0xCA7E1C);       /* the table thing_prices */
    Part *table = out_table("shop_kinds", 6);

    for (int i = 0; i < table_count(table); i++) {
        Place at = VER(0xD8FB84, 0xCA7E04) + 6 * i, from_first = near_to(at, u16_at(rom, at + 4)) - prices;
        Bytes made = { 0 };

        if (from_first < 0 || from_first % 2 || from_first / 2 >= PRICES)
            stop("%06llX: %04X is no place of a price", (unsigned long long)at + 4, u16_at(rom, at + 4));
        put16(&made, u16_at(rom, at));
        put16(&made, u16_at(rom, at + 2));
        put16(&made, (unsigned)(from_first / 2));
        table_add(table, made.data, made.count);
    }
}

/* Texts without links, one behind the other. */
static void texts(const Source *rom)
{
    const int last = COUNT(text_places) - 1;
    Part *table = out_table("shop_texts", 0);

    for (int i = 0; i < last; i++) {
        Place at = text_places[i][converting_jp], following = text_places[i + 1][converting_jp];

        add_link(table, at, "SHOP_TEXTS");
        while (u8_at(rom, at) != TEXT_END)
            at++;
        if (at + 1 != following)
            stop("%06llX: the text does not end at %06llX", (unsigned long long)at, (unsigned long long)following);
    }
    set_stretch(out_set("SHOP_TEXTS", NULL), text_places[0][converting_jp], text_places[last][converting_jp]);
}

void walk_ring_look(const Source *rom)
{
    goods(rom);
    kinds(rom);
    texts(rom);
}
