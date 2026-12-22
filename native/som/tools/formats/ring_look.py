"""What the shops of the ring menus sell and say: the sets SHOP_GOODS and SHOP_TEXTS, and the tables shop_goods, shop_kinds
and shop_texts."""

import struct

END = 0xFF                  # behind the last code of a shop's list
RING_ENTRIES = 12           # a ring has no more, so a longer list is not read on
PRICES = 75                 # entries of thing_prices

# The shopkeeper's texts in bank D9 for US and JP, in the order of enum ShopText (src/menu/shop.h); the end of the last behind.
TEXTS = ((0xD9FE20, 0xD9FE20), (0xD9FE2D, 0xD9FE2B), (0xD9FE49, 0xD9FE39), (0xD9FE65, 0xD9FE4A), (0xD9FE7E, 0xD9FE59),
         (0xD9FE96, 0xD9FE6C), (0xD9FEB5, 0xD9FE78), (0xD9FED1, 0xD9FE8C), (0xD9FEEC, 0xD9FE9F))
TEXTS_END = (0xD9FEF4, 0xD9FEAC)
TEXT_END = 0


def walk(rom, out):
    goods(rom, out)
    kinds(rom, out)
    texts(rom, out)


def goods(rom, out):
    """16 links, then the lists they lead to, then the smith's prices."""
    links = rom.ver(0xD8FC32, 0xCA7EB2)
    first = rom.ver(0xD8FC52, 0xCA7ED2)
    end = rom.ver(0xD8FCFB, 0xCA7F7B)
    lists = out.set('SHOP_GOODS', follow=goods_list)
    lists.stretch(first, end)
    table = out.table('shop_goods')
    for i in range(table.count):
        at = links + 2 * i
        to = rom.near(at, rom.u16(at))
        if not first <= to < end:
            raise ValueError(f'{at:06X}: the goods of shop {i} are at {to:06X}')
        table.add_link(to, 'SHOP_GOODS')


def goods_list(rom, s, at):
    count = 0
    while count < RING_ENTRIES and rom.u8(at + count) != END:
        count += 1
    s.plain(at, count + (count < RING_ENTRIES))


def kinds(rom, out):
    """Records of three words: the first of the shops' codes, the number that one has in the bags, and the place of the kind's
    prices, which becomes an index of thing_prices."""
    at = rom.ver(0xD8FB84, 0xCA7E04)
    prices = rom.ver(0xD8FB9C, 0xCA7E1C)            # the table thing_prices
    table = out.table('shop_kinds', entry=6)
    for i in range(table.count):
        code, number, link = (rom.u16(at + 6 * i + 2 * field) for field in range(3))
        index, rest = divmod(rom.near(at, link) - prices, 2)
        if rest or not 0 <= index < PRICES:
            raise ValueError(f'{at + 6 * i + 4:06X}: {link:04X} is no place of a price')
        table.add(struct.pack('<HHH', code, number, index))


def texts(rom, out):
    """Texts without links, one behind the other."""
    places = [rom.ver(*pair) for pair in TEXTS]
    end = rom.ver(*TEXTS_END)
    for place, following in zip(places, places[1:] + [end]):
        text = rom.bytes(place, following - place)
        if text[-1] != TEXT_END or TEXT_END in text[:-1]:
            raise ValueError(f'{place:06X}: the text does not end at {following:06X}')
    out.set('SHOP_TEXTS').stretch(places[0], end)
    table = out.table('shop_texts')
    for place in places:
        table.add_link(place, 'SHOP_TEXTS')
