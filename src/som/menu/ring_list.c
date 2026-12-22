/* What is on a ring: the list of its icons for each kind of ring, and the marks of its entries. */
#include "som.h"

enum {
    RING_ITEMS = 0, RING_MAGIC = 1, RING_SETTINGS = 2, RING_WEAPONS = 3, RING_HELMETS = 4, RING_ARMOR = 5,
    RING_ACCESSORIES = 6, RING_ALL_GEAR = 7
};
enum { SHOP_BUY = 1, SHOP_SELL = 2, SHOP_FORGE = 3 };           /* $1847 */
enum { BOY = 0, GIRL = 1, SPRITE_CHILD = 2 };
enum { GEAR_CHANGED = 0x02, INNER_CHOICE = 0x80 };              /* bits of $1803 */
enum { ICON_LIST = 0x1880, LIST_END = 0xFFFF, LIST_FLAG_WORDS = 16 };
enum { NOT_ALLOWED = 0x4000 };                                  /* bit of an entry's word at $18A0 */
enum { NOTHING = 0xFF, THING = 0x3F, WEARER = 0xC0 };           /* a byte of the bags */
enum { WEAPON_SLOTS = 0x54, WEAPON_KINDS = 8, FORMS = 9, GEAR_SLOTS = 11 };
enum { GIRL_MAGIC = 0x38, SPRITE_MAGIC = 0x07, LAST_ELEMENT = 7 };

/*
 * @routine D0:C800 RingGearPlaces
 * WHAT IT DOES: Tells where the things of the armor ring that is open are kept.
 * HOW: By the ring in $1809: helmets, body armor, accessories; any other gives the weapons' places. Ring 7
 * counts as body armor.
 * WAITS: no.
 * Entry: nothing. Exit: the number of the kind's first thing, its first place in the bags at $CC00, and
 * where in a character's numbers the worn one is.
 */
struct r_a16_x16_y16 RingGearPlaces(void)
{
    switch (rd16(ring_kind) & 0xFF) {
    case RING_HELMETS:
        return (struct r_a16_x16_y16){ 0, 0x24, 0x60 };
    case RING_ARMOR:
    case RING_ALL_GEAR:
        return (struct r_a16_x16_y16){ 0x15, 0x30, 0x61 };
    case RING_ACCESSORIES:
        return (struct r_a16_x16_y16){ 0x2A, 0x3C, 0x62 };
    default:
        return (struct r_a16_x16_y16){ 0, WEAPON_SLOTS, 0x63 };
    }
}

/*
 * @routine D0:C83F RingHideSprites
 * WHAT IT DOES: Puts all of the ring's sprites off the screen.
 * HOW: Line $E8 for the nineteen from $082C on: three marks, the frame's four corners, twelve entries.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingHideSprites(void)
{
    enum { FIRST_LINE = 0x082D, LINES_END = 0x0878, OFF_SCREEN = 0xE8 };

    for (u16 line = FIRST_LINE; line < LINES_END; line = (u16)(line + 4)) {
        wr8(DP(at_pointer, line), OFF_SCREEN);
    }
}

/*
 * @routine D0:CE5D RingChosenSpell
 * WHAT IT DOES: Works out the number of the spell that is chosen, and looks up its cost and its targets.
 * HOW: Six spells for each element, the sprite child's three first, then the girl's. The spell chosen in
 * an element is remembered at $1878, the girl's in bits 4 and 5, the sprite child's in bits 0 and 1. The
 * girl's last element is number 7, but its spells stand with the ones of the sprite child's number 6.
 * WAITS: no.
 * Entry: nothing. Exit: the spell's number, also at $1839 and $19F1.
 */
u8 RingChosenSpell(void)
{
    enum { SPELLS = 6, GIRL_FIRST = 3, GIRL_LAST_ELEMENT = 7 * SPELLS };

    u8 element, spell;
    if (rd8(ring_character) & GIRL) {
        element = LO(RingGirlElement().x);
        spell = (u8)(element * SPELLS);
        if (spell >= GIRL_LAST_ELEMENT) {
            spell = (u8)(spell - SPELLS);
        }
        u8 remembered = (rd8(ring_spell_entries + element) >> 4) & 3;
        spell = (u8)(spell + remembered + GIRL_FIRST);
    } else {
        element = LO(RingSpriteElement().x);
        spell = (u8)(element * SPELLS);
        spell = (u8)(spell + (rd8(ring_spell_entries + element) & 3));
    }
    wr8(ring_spell, spell);
    wr8(menu_action_what, spell);
    wr8(ring_element, element);
    return RingSpellData(rd8(ring_spell));
}

/*
 * @routine D0:CEBF RingSpellData
 * WHAT IT DOES: Looks up what a spell costs and at whom it can go.
 * HOW: Records of 64 bytes from D0:2AC0 on. The cost goes to $1843, the targets to $1842.
 * WAITS: no.
 * Entry: the spell's number. Exit: the number of the chosen spell.
 */
u8 RingSpellData(u8 spell)
{
    u16 record = (u16)(spell << 6);
    wr8(spell_cost, rd8(spell_record_cost + record));
    wr8(target_kind, rd8(spell_targets + record));
    return rd8(ring_spell);
}

/*
 * @routine D0:CF48 RingMakeList
 * WHAT IT DOES: Makes the list of the icons of the ring that is to open.
 * HOW: A shop's goods have a list of their own; all other rings are made from what the party has.
 * WAITS: no.
 * Entry: nothing. Exit: the list at $1880, ending with $FFFF.
 */
void RingMakeList(void)
{
    wr16(ring_turned, 0);
    wr8(ring_entry, 0);
    if (rd8(ring_menu_kind) == SHOP_BUY) {
        ShopRingGoods();
    } else {
        RingListOwned();
    }
}

/*
 * @routine D0:CF61 ShopRingGoods
 * WHAT IT DOES: Makes the list of a shop's goods.
 * HOW: The shop's list has one byte for each thing, counted from 1, and ends with $FF or after twelve. The
 * things' icons are in the table at D8:FD7E.
 * WAITS: no.
 * Entry: the list's place in $183C. Exit: nothing.
 */
void ShopRingGoods(void)
{
    enum { MOST = 12 };

    RingClearMarks();
    u16 from = rd16(ring_goods);
    u16 entry = ICON_LIST;
    while ((u16)(from - rd16(ring_goods)) != MOST) {
        u16 thing = rd16(ring_data_bank + from) & 0xFF;
        from++;
        if (thing == NOTHING) {
            break;
        }
        u16 icon = rd16(thing_icons + (u16)(thing * 2 - 2));
        wr16(at_pointer + entry, icon);
        entry = (u16)(entry + 2);
    }
    wr16(at_pointer + entry, LIST_END);
    RingTurnList();
}

/*
 * @routine D0:CF9C RingListOwned
 * WHAT IT DOES: Makes the list of a ring from what the party has.
 * HOW: The table at D8:FD60 begins with a word for each ring that says where its icons are; it goes to
 * $1828. Then the list, its end, and the turning to the entry that was chosen last.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingListOwned(void)
{
    u8 ring = (u8)(rd8(ring_kind) << 1);
    wr16(ring_icons_place, rd16(ring_icon_tables + ring));
    u16 end = RingListEntries(ICON_LIST);
    wr16(at_pointer + end, LIST_END);
    RingMarkRefusedFar();
    RingTurnList();
}

/* The three spells of the element that is open, as far as they are known. */
static u16 list_spells(u16 entry)
{
    struct r_a8_x16 element;
    u16 remembered;

    if ((rd16(ring_character) & 0xFF) == GIRL) {
        element = RingGirlElement();
        remembered = (rd16(ring_spell_entries + element.x) & 0xF0) >> 4;
    } else {
        element = RingSpriteElement();
        remembered = rd16(ring_spell_entries + element.x) & 0x0F;
    }
    wr16(ring_turned, remembered);

    u16 number = element.x;
    if (number == LAST_ELEMENT) {
        number--;
    }
    u16 spell = (u16)(number * 6);
    if (rd16(ring_character) & GIRL) {
        spell = (u16)(spell + 3);
    }
    wr16(swap_first_record, spell);
    wr16(ring_icons_place, rd16(spell_icon_tables + (u16)(number << 1)));

    struct r_a16_x16_y16 at = { element.a, 0, entry };
    for (int i = 0; i < 3; i++) {
        at = RingListSpell(at.a, at.x, at.y);
    }
    return at.y;
}

/*
 * @routine D0:CFC1 RingListEntries
 * WHAT IT DOES: Puts the entries of a ring on the list.
 * HOW: Through the table at D0:CFEC by the ring; an open element's three spells here. When selling, the
 * rings of magic, settings and weapons have nothing to offer. The entry to open the ring at goes to $182E.
 * The spells' icons are found through D8:FD70 by the element, the last two sharing a place.
 * WAITS: no.
 * Entry: where the first entry goes. Exit: where the end mark goes.
 */
u16 RingListEntries(u16 entry)
{
    if (rd8(ring_menu_kind) == SHOP_SELL) {
        u8 ring = rd8(ring_kind);
        if (ring != RING_ITEMS && ring < RING_HELMETS) {
            return entry;
        }
    }
    RingClearMarks();
    if (rd16(ring_pick_flags) & INNER_CHOICE) {
        return list_spells(entry);
    }
    u16 index = (u16)((rd16(ring_kind) & 0xFF) << 1);
    return RingListTable(index, entry);
}

/*
 * @routine D0:D058 RingListSpell
 * WHAT IT DOES: Puts one spell of an element on the list if it is known.
 * HOW: An element has six words, the sprite child's three and the girl's. Bit 7 of a word says that the
 * spell's icon has two pictures; it becomes bit 15 of the entry's word at $18A0. Bit 14 of that word is
 * set if the character cannot cast the spell now.
 * WAITS: no.
 * Entry: a bit for each spell, this one's lowest; twice its number in the element; where the entry goes.
 * Exit: all three for the next spell.
 */
struct r_a16_x16_y16 RingListSpell(u16 known, u16 spell, u16 entry)
{
    enum { TWO_PICTURES = 0x80, GIRL_WORDS = 6 };

    if (known & 1) {
        u16 from = spell;
        if ((rd16(ring_character) & 0xFF) == GIRL) {
            from = (u16)(from + GIRL_WORDS);
        }
        from = (u16)(from + rd16(ring_icons_place));
        u16 icon = rd16(VER(ring_data_bank, ring_tables_bank) + from) & 0xFF7F;
        wr16(at_pointer + entry, icon);
        u8 pictures = rd8(VER(ring_data_bank, ring_tables_bank) + from) & TWO_PICTURES;
        wr8(at_pointer + 33 + entry, pictures);
        (void)RingSpellData(rd8(swap_first_record));
        if (!RingCheckMagicPoints().c) {
            wr16(at_pointer + 32 + entry, rd16(at_pointer + 32 + entry) | NOT_ALLOWED);
        }
        entry = (u16)(entry + 2);
    }
    inc16(swap_first_record);
    return (struct r_a16_x16_y16){ known >> 1, (u16)(spell + 2), entry };
}

/*
 * @routine D0:D0B0 RingGirlElement
 * WHAT IT DOES: Finds the element at which the girl's magic ring stands.
 * HOW: $1874 counts only the elements of which she has spells: bits 3 to 5 of the bytes at $E3C8. More
 * than seven are never counted.
 * WAITS: no.
 * Entry: nothing. Exit: her spells of the element in bits 0 to 2, and the element's number.
 */
struct r_a8_x16 RingGirlElement(void)
{
    enum { MOST = 7 };

    u8 left = (u8)(rd8(ring_girl_entry) + 1);
    if (left >= MOST) {
        left = MOST;
    }
    u16 element = 0;
    do {
        while ((rd8(girl_spells + element) & GIRL_MAGIC) == 0) {
            element++;
        }
        element++;
        left--;
    } while (left != 0);
    element--;
    return (struct r_a8_x16){ rd8(girl_spells + element) >> 3, element };
}

/*
 * @routine D0:D0DA RingSpriteElement
 * WHAT IT DOES: Finds the element at which the sprite child's magic ring stands.
 * HOW: $1875 counts only the elements of which the child has spells: bits 0 to 2 of the bytes at $E5C8.
 * WAITS: no.
 * Entry: nothing. Exit: the element's byte, and the element's number.
 */
struct r_a8_x16 RingSpriteElement(void)
{
    u8 left = (u8)(rd8(ring_sprite_entry) + 1);
    u16 element = 0;
    do {
        while ((rd8(sprite_spells + element) & SPRITE_MAGIC) == 0) {
            element++;
        }
        element++;
        left--;
    } while (left != 0);
    element--;
    return (struct r_a8_x16){ rd8(sprite_spells + element), element };
}

/*
 * @routine D0:D0FB RingListItems
 * WHAT IT DOES: Puts the items of the pack on the list.
 * HOW: The twelve bytes at $CC48 hold the item in the low five bits; $FF is an empty place, and numbers
 * from 13 on are passed over. The ring opens at the entry in $1873.
 * WAITS: no.
 * Entry: where the first entry goes. Exit: where the next one would.
 */
u16 RingListItems(u16 entry)
{
    enum { PLACES = 12, KINDS = 13 };

    for (u16 place = 0; place < PLACES; place++) {
        u16 item = rd16(pack_items + place) & 0xFF;
        if (item != NOTHING) {
            item &= 0x1F;
            if (item < KINDS) {
                entry = RingListAdd(item, entry);
            }
        }
    }
    wr16(ring_turned, rd16(ring_items_entry) & 0xFF);
    RingListReturn();
    return entry;
}

/*
 * @routine D0:D127 RingListReturn
 * WHAT IT DOES: Nothing.
 * HOW: The return that two of the lists share.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingListReturn(void)
{
}

/*
 * @routine D0:D128 RingListMagic
 * WHAT IT DOES: Puts the elements of which the character has spells on the list.
 * HOW: Seven elements, from the bytes at $E3C8 for the girl and $E5C8 for the sprite child; the girl's
 * seventh is the byte after it. The icons have a place more for that, so hers is one further on. The boy
 * has no magic. The ring opens at the entry in $1874 or $1875.
 * WAITS: no.
 * Entry: where the first entry goes. Exit: where the next one would.
 */
u16 RingListMagic(u16 entry)
{
    enum { ELEMENTS = 7, SEVENTH = 6 };

    if ((rd16(ring_character) & 0xFF) == BOY) {
        RingListReturn();
        return entry;
    }
    for (u16 element = 0; element < ELEMENTS; element++) {
        u8 spells;
        if (rd8(ring_character) == GIRL) {
            spells = rd8(girl_spells + element);
            if (element == SEVENTH) {
                spells = rd8(girl_spells + 1 + element);
            }
        } else {
            spells = rd8(sprite_spells + element);
        }
        if (spells == 0) {
            continue;
        }
        u16 icon = (u16)((element << 1) + rd16(ring_icons_place));
        if (element >= SEVENTH && (rd16(ring_character) & 0xFF) != SPRITE_CHILD) {
            icon = (u16)(icon + 2);
        }
        wr16(AT(0x00, entry), rd16(ring_icon_tables + icon));
        entry = (u16)(entry + 2);
    }
    u16 stands = rd16(ring_girl_entry);
    if ((rd16(ring_character) & 0xFF) != GIRL) {
        stands = rd16(ring_sprite_entry);
    }
    wr16(ring_turned, stands & 0xFF);
    return entry;
}

/*
 * @routine D0:D1AE RingListSettings
 * WHAT IT DOES: Puts the seven settings on the list.
 * HOW: All of them, always. The ring opens at the entry in $1876.
 * WAITS: no.
 * Entry: where the first entry goes. Exit: where the next one would.
 */
u16 RingListSettings(u16 entry)
{
    enum { SETTINGS = 7 };

    u16 icon = rd16(ring_icons_place);
    for (int i = 0; i < SETTINGS; i++) {
        wr16(AT(0x00, entry), rd16(ring_icon_tables + icon));
        entry = (u16)(entry + 2);
        icon = (u16)(icon + 2);
    }
    wr16(ring_turned, rd16(ring_settings_entry) & 0xFF);
    return entry;
}

/*
 * @routine D0:D1CF RingListWeapons
 * WHAT IT DOES: Puts the party's weapons on the list, each with the mark of who holds it.
 * HOW: Eight places in the bags, one for each kind. $182A gets where in a character's numbers the weapon
 * is, $182C the first place.
 * WAITS: no.
 * Entry: where the first entry goes. Exit: where the next one would.
 */
u16 RingListWeapons(u16 entry)
{
    wr16(ring_worn_place, 0x63);
    u16 place = WEAPON_SLOTS;
    wr16(ring_first_place, place);
    for (int i = 0; i < WEAPON_KINDS; i++) {
        u16 held = rd16(names_and_pack + place) & 0xFF;
        if (held != NOTHING) {
            u16 weapon = RingThingNumber(LO(held), LO(place));
            RingNoteWearer(place);
            entry = RingListAdd(weapon, entry);
        }
        place++;
    }
    return entry;
}

/*
 * @routine D0:D1FB RingThingNumber
 * WHAT IT DOES: Gives the number of a thing from its byte in the bags.
 * HOW: The low six bits. For the weapon ring they are only the weapon's form, and nine times the kind,
 * which is the place's number among the weapons, is added.
 * WAITS: no.
 * Entry: the byte, its place in the bags. Exit: the number.
 */
u16 RingThingNumber(u8 held, u8 place)
{
    u16 number = held & THING;
    if ((rd16(ring_kind) & 0xFF) == RING_WEAPONS) {
        u8 kind = (u8)(place - WEAPON_SLOTS);
        number = (u16)(number + (u8)(kind * FORMS));
    }
    return number;
}

/*
 * @routine D0:D22F RingListGear
 * WHAT IT DOES: Puts the helmets, the body armor or the accessories on the list, each with its wearer's
 * mark.
 * HOW: The kind's places come from RingGearPlaces. Only eleven of the twelve are looked at. The icons are
 * counted from the kind's first thing.
 * WAITS: no.
 * Entry: where the first entry goes. Exit: where the next one would.
 */
u16 RingListGear(u16 entry)
{
    struct r_a16_x16_y16 kind = RingGearPlaces();
    wr16(ring_first_place, kind.x);
    wr16(ring_worn_place, kind.y);
    wr16(ring_goods, kind.a);
    u16 place = kind.x;
    for (int i = 0; i < GEAR_SLOTS; i++) {
        u16 thing = rd16(names_and_pack + place) & 0xFF;
        if (thing != NOTHING) {
            thing &= THING;
            RingNoteWearer(place);
            thing = (u16)(thing - rd16(ring_goods));
            entry = RingListAdd(thing, entry);
        }
        place++;
    }
    return entry;
}

/*
 * @routine D0:D263 RingListAdd
 * WHAT IT DOES: Puts an icon on the list.
 * HOW: From the ring's icons, whose place behind D8:FD60 is in $1828.
 * WAITS: no.
 * Entry: the icon's number in the ring, where the entry goes. Exit: where the next one goes.
 */
u16 RingListAdd(u16 number, u16 entry)
{
    u16 icon = (u16)((number << 1) + rd16(ring_icons_place));
    wr16(AT(0x00, entry), rd16(ring_icon_tables + icon));
    return (u16)(entry + 2);
}

/*
 * @routine D0:D275 RingNoteWearerFar
 * WHAT IT DOES: RingNoteWearer for the other banks.
 * HOW: A call with a far return.
 * WAITS: no.
 * Entry: the thing's place in the bags. Exit: nothing.
 */
void RingNoteWearerFar(u16 place)
{
    RingNoteWearer(place);
}

/*
 * @routine D0:D279 RingNoteWearer
 * WHAT IT DOES: Notes in the list who has a thing equipped, and opens the ring at it if it is the
 * character whose ring it is.
 * HOW: The wearer, counted from 1, is in the top two bits of the thing's byte and goes into the entry's
 * word at $18A0. Weapons may have gaps between them, so their entry is counted out. After an exchange,
 * with the ring open and bit 1 of $1803 set, the entry is found as the ring stands turned now, and $182E
 * is left alone.
 * WAITS: no.
 * Entry: the thing's place in the bags; the first place of the kind in $182C. Exit: nothing.
 */
void RingNoteWearer(u16 place)
{
    u16 entry = (u16)((place - rd16(ring_first_place)) << 1);
    u8 held = rd8(names_and_pack + place);
    if (rd8(ring_kind) == RING_WEAPONS) {
        u16 number = 0;
        for (u16 before = rd16(ring_first_place); before != place; before++) {
            if (rd8(names_and_pack + before) != NOTHING) {
                number++;
            }
        }
        entry = (u16)(number << 1);
    }

    u16 wearer = (held & WEARER) >> 6;
    if (wearer != 0 && (u8)(wearer - 1) == rd8(ring_character) && !(rd8(ring_pick_flags) & GEAR_CHANGED)) {
        wr16(ring_turned, entry >> 1);
    } else if (rd8(ring_pick_flags) & GEAR_CHANGED) {
        u8 turned = (u8)((LO(entry) >> 1) - rd8(ring_turned));
        if (turned & 0x80) {
            turned = (u8)(turned + rd8(ring_count) - 1);
        }
        entry = (u16)(turned << 1);
    }
    wr16(ring_entry_marks + entry, wearer);
}

/*
 * @routine D0:D308 RingClearMarks
 * WHAT IT DOES: Clears the words that go with the entries of the list.
 * HOW: Sixteen words at $18A0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingClearMarks(void)
{
    for (u16 i = 0; i < LIST_FLAG_WORDS; i++) {
        wr16(ring_entry_marks + i * 2u, 0);
    }
}

/* Moves every entry and its word one place forward; the first becomes the last. */
static void turn_list(void)
{
    u16 icon = rd16(ring_icon_list);
    u16 mark = rd16(ring_entry_marks);
    u16 at = 0;

    for (;;) {
        u16 next = rd16(ring_icon_list + 2 + at);
        if (next == LIST_END) {
            break;
        }
        wr16(ring_icon_list + at, next);
        next = rd16(ring_entry_marks + 2 + at);
        wr16(ring_entry_marks + at, next);
        at = (u16)(at + 2);
    }
    wr16(ring_entry_marks + at, mark);
    wr16(ring_icon_list + at, icon);
}

/*
 * @routine D0:D319 RingTurnList
 * WHAT IT DOES: Turns the list so that the ring opens at the right entry, and adds the bin to the armor
 * rings.
 * HOW: One entry at a time, as often as $182E says; at the smith's as often as $1846 says. The bin is the
 * icon at D8:FF16, always the last entry, and only in a character's own menu.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingTurnList(void)
{
    if (rd8(ring_menu_kind) == SHOP_FORGE) {
        wr16(ring_turned, rd8(ring_element));
    }
    if (rd16(ring_turned) != 0) {
        u16 left = rd16(ring_turned);
        do {
            turn_list();
            left--;
        } while (left != 0);
    }

    if ((rd16(ring_kind) & 0xFF) < RING_HELMETS || (rd16(ring_menu_kind) & 0xFF) != 0) {
        return;
    }
    u16 end = 0;
    while (rd16(ring_icon_list + end) != LIST_END) {
        end = (u16)(end + 2);
    }
    wr16(ring_icon_list + 2 + end, LIST_END);
    wr16(ring_icon_list + end, rd16(ring_bin_picture));
    wr16(ring_icon_list + 2 + end, LIST_END);
}
