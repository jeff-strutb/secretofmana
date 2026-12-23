/* ring_list.c: what is on a ring: the list of its icons for each kind of ring, and the marks of its entries. */
#include "menu/ring_list.h"

#include "input/told.h"
#include "menu/ring_buttons.h"
#include "plus/plus.h"

enum { SPELLS_SHOWN = 3, LAST_ELEMENT = 7 };
enum { MAGIC_OF_SPRITE = 0x07, MAGIC_OF_GIRL = 0x38 };          /* bits of spells_known */
enum { TWO_PICTURES = 0x80 };                                   /* bit of a spell's RingIcon.picture */
enum { ITEMS_IN_USE = 13, SHOP_MOST = 12, SHOP_END = 0xFF };

/* data.ring_icons: where the icons of each ring begin */
static const u8 first_icon[RING_KINDS] = {
    ICONS_ITEMS, ICONS_ELEMENTS, ICONS_SETTINGS, ICONS_WEAPONS, ICONS_HELMETS, ICONS_ARMOUR, ICONS_ACCESSORIES
};

/* Behind the last entry of the list. */
static const RingIcon end_mark = { 0xFF, 0xFF };

static bool is_end(int at)
{
    return ring.list[at].icon.picture == end_mark.picture && ring.list[at].icon.colours == end_mark.colours;
}

/*
 * @routine D0:C800 RingGearPlaces
 * WHAT IT DOES: Tells where the things of a kind of ring are kept.
 */
RingGear RingGearPlaces(RingKind kind)
{
    switch (kind) {
    case RING_HELMETS:
        return (RingGear){ PACK_HELMETS, 0 };
    case RING_ARMOUR:
        return (RingGear){ PACK_ARMOUR, 21 };
    case RING_ACCESSORIES:
        return (RingGear){ PACK_ACCESSORIES, 42 };
    default:
        return (RingGear){ PACK_WEAPONS, 0 };
    }
}

/*
 * @routine D0:C83F RingHideSprites
 * WHAT IT DOES: Puts all of the ring's sprites off the screen: marks, frame, entries.
 */
void RingHideSprites(void)
{
    for (int i = RING_MARK_SPRITES; i < RING_SPRITES_END; i++)
        g.sprites[i].y = RING_LINE_HIDDEN;
}

/*
 * @routine D0:D0B0 RingGirlElement
 * @routine D0:D0DA RingSpriteElement
 * WHAT IT DOES: Finds the element at which the ring of magic stands.
 * HOW: The ring counts only the elements of which the hero has spells. The girl's are never counted beyond seven. It is
 * asked only while the ring of magic is open, which has at least one element.
 */
int RingMagicElement(void)
{
    const u8 *known = RingHero()->spells_known;
    bool girl = ring.hero == GIRL;
    int left = ring.magic_left_at[ring.hero];
    int element = 0;

    if (girl && left > 6)
        left = 6;
    for (;; element++) {
        if (known[element] & (girl ? MAGIC_OF_GIRL : MAGIC_OF_SPRITE)) {
            if (left == 0)
                return element;
            left--;
        }
    }
}

/* The first of the three spells the hero has of an element, in data.spells. The girl's last element is number 7, but its
   spells stand behind those of the sprite child's last, number 6. */
static int first_spell(int element)
{
    int row = element == LAST_ELEMENT ? LAST_ELEMENT - 1 : element;

    return row * SPELLS_OF_SPIRIT + (ring.hero == GIRL ? SPELLS_SHOWN : 0);
}

/*
 * @routine D0:CE5D RingChosenSpell
 * WHAT IT DOES: Works out the number of the spell that is chosen: the one its element was left at.
 */
int RingChosenSpell(void)
{
    int element = RingMagicElement();

    return first_spell(element) + ring.spell_left_at[ring.hero][element];
}

/*
 * @routine D0:D308 RingClearMarks
 * WHAT IT DOES: Clears what goes with the icons of the list.
 */
void RingClearMarks(void)
{
    for (int at = 0; at < RING_PLACES; at++) {
        ring.list[at].wearer = 0;
        ring.list[at].refused = false;
        ring.list[at].two_pictures = false;
    }
}

/*
 * @routine D0:D263 RingListAdd
 * WHAT IT DOES: Puts an icon on the list. The result is where the next one goes.
 */
static int add(int at, int icon)
{
    ring.list[at].icon = data.ring_icons[icon];
    return at + 1;
}

/*
 * @routine D0:D058 RingListSpell
 * WHAT IT DOES: Puts the spells of the element that is open on the list, as far as they are known. One the hero cannot
 * cast now is refused.
 */
static int list_spells(void)
{
    int element = RingMagicElement();
    int known = RingHero()->spells_known[element] >> (ring.hero == GIRL ? 3 : 0);
    int at = 0;

    ring.turned = ring.spell_left_at[ring.hero][element];
    for (int i = 0; i < SPELLS_SHOWN; i++) {
        int spell = first_spell(element) + i;
        RingListed *listed = &ring.list[at];

        if (!(known >> i & 1))
            continue;
        at = add(at, ICONS_SPELLS + spell);
        listed->two_pictures = (listed->icon.picture & TWO_PICTURES) != 0;
        listed->icon.picture &= (u8)~TWO_PICTURES;
        listed->refused = !RingCheckMagicPoints(data.spells[spell].cost);
    }
    return at;
}

/*
 * @routine D0:D0FB RingListItems
 * WHAT IT DOES: Puts the items of the pack on the list; an empty place has a number behind the last item's.
 */
static int list_items(void)
{
    int at = 0;

    for (int i = 0; i < PACK_ITEM_PLACES; i++) {
        int item = g.pack[PACK_ITEMS + i].thing;

        if (item < ITEMS_IN_USE)
            at = add(at, ICONS_ITEMS + item);
    }
    ring.turned = ring.items_left_at;
    return at;
}

/*
 * @routine D0:D128 RingListMagic
 * WHAT IT DOES: Puts the elements of which the hero has spells on the list. The boy has no magic. The girl's seventh is the
 * one behind it, and so is its icon.
 */
static int list_elements(void)
{
    const u8 *known = RingHero()->spells_known;
    int at = 0;

    if (ring.hero == BOY)
        return at;
    for (int i = 0; i < LAST_ELEMENT; i++) {
        int element = i == LAST_ELEMENT - 1 && ring.hero == GIRL ? LAST_ELEMENT : i;

        if (known[element] != 0)
            at = add(at, ICONS_ELEMENTS + element);
    }
    ring.turned = ring.magic_left_at[ring.hero];
    return at;
}

bool RingHasSetting(int setting)
{
    return !(setting == SETTING_CONTROLLERS && ring.no_controller_edit) && !(setting == SETTING_ACTION_GRID && ring.no_action_grid);
}

/*
 * @routine D0:D1AE RingListSettings
 * WHAT IT DOES: Puts the seven settings on the list, without Controller Edit for a player who has no controls to set, and without the
 * action grid while the companions fight by a script that does not ask for it.
 */
static int list_settings(void)
{
    int at = 0;

    ring.no_controller_edit = !told_flag(ring.player, TOLD_CAN_SET);
    ring.no_action_grid = plus(PLUS_BETTER_CPU_ALLIES);
    for (int setting = 0; setting < SETTINGS; setting++) {
        if (setting == ring.settings_left_at)
            ring.turned = at;
        if (RingHasSetting(setting))
            at = add(at, ICONS_SETTINGS + setting);
    }
    return at;
}

/*
 * @routine D0:D1CF RingListWeapons
 * WHAT IT DOES: Puts the party's weapons on the list, each with the mark of who holds it.
 */
static int list_weapons(void)
{
    int at = 0;

    for (int place = PACK_WEAPONS; place < PACK_PLACES; place++) {
        if (g.pack[place].thing == PACK_FREE)
            continue;
        RingNoteWearer(place);
        at = add(at, ICONS_WEAPONS + RingThingNumber(place));
    }
    return at;
}

/*
 * @routine D0:D22F RingListGear
 * WHAT IT DOES: Puts the helmets, the body armour or the accessories on the list, each with its wearer's mark.
 */
static int list_gear(void)
{
    RingGear gear = RingGearPlaces(ring.kind);
    int at = 0;

    for (int place = gear.first_place; place < gear.first_place + PACK_ROW_USED; place++) {
        if (g.pack[place].thing == PACK_FREE)
            continue;
        RingNoteWearer(place);
        at = add(at, first_icon[ring.kind] + RingThingNumber(place) - gear.first_thing);
    }
    return at;
}

/*
 * @routine D0:CFC1 RingListEntries
 * WHAT IT DOES: Puts the entries of a ring on the list, and notes how far it is to be turned. When selling, the rings of
 * magic, settings and weapons have nothing to offer. The result is how many there are.
 */
static int list_entries(void)
{
    if (ring.menu == RING_MENU_SELL && ring.kind != RING_ITEMS && ring.kind < RING_HELMETS)
        return 0;
    RingClearMarks();
    if (ring.spells_open)
        return list_spells();
    switch (ring.kind) {
    case RING_ITEMS:
        return list_items();
    case RING_MAGIC:
        return list_elements();
    case RING_SETTINGS:
        return list_settings();
    case RING_WEAPONS:
        return list_weapons();
    default:
        return list_gear();
    }
}

/*
 * @routine D0:CF61 ShopRingGoods
 * WHAT IT DOES: Makes the list of a shop's goods, twelve at most.
 */
static int list_goods(void)
{
    int at = 0;

    RingClearMarks();
    while (at < SHOP_MOST && ring.goods[at] != SHOP_END)
        at = add(at, ring.goods[at] + ICONS_SHOP_CODES);
    return at;
}

/* Moves every entry one place forward; the first becomes the last. */
static void turn_list(void)
{
    RingListed first = ring.list[0];
    int at = 0;

    for (; !is_end(at + 1); at++)
        ring.list[at] = ring.list[at + 1];
    ring.list[at] = first;
}

static int count_list(void)
{
    int count = 0;

    while (!is_end(count))
        count++;
    return count;
}

/*
 * @routine D0:D319 RingTurnList
 * WHAT IT DOES: Turns the list so that the ring opens at the right entry, and adds the bin, always the last entry, to the
 * rings of armour in a hero's own menu.
 * HOW: Original: a list without entries is turned too. After all items were sold the entry the ring of items was left at
 * is brought back, and the turning then moves what an earlier ring had left behind the end mark to the front: the empty
 * ring of items opens with icons of that ring. So the marks move, and the count is taken only afterwards. There is always
 * another end mark behind the first place, since the first ring of a game has entries.
 */
static void turn_to_entry(void)
{
    if (ring.menu == RING_MENU_FORGE)
        ring.turned = ring.smith_entry;
    for (int i = 0; i < ring.turned; i++)
        turn_list();
    if (ring.kind >= RING_HELMETS && ring.menu == RING_MENU_CHARACTER) {
        int end = count_list();

        ring.list[end].icon = data.ring_icons[ICON_BIN];
        ring.list[end + 1].icon = end_mark;
    }
}

/*
 * @routine D0:CF48 RingMakeList
 * @routine D0:CF9C RingListOwned
 * @routine C0:715D RingCount
 * WHAT IT DOES: Makes the list of the ring that is to open, from a shop's goods or from what the party has, and counts it.
 */
void RingMakeList(void)
{
    ring.turned = 0;
    ring.entry = 0;
    if (ring.menu == RING_MENU_BUY) {
        ring.list[list_goods()].icon = end_mark;
    } else {
        ring.list[list_entries()].icon = end_mark;
        RingMarkRefused();
    }
    turn_to_entry();
    ring.count = count_list();
}

/*
 * @routine D0:D1FB RingThingNumber
 * WHAT IT DOES: Gives the number of the thing at a place of the pack. A place among the weapons has only the weapon's form;
 * nine times the kind is added.
 */
int RingThingNumber(int place)
{
    int thing = g.pack[place].thing;

    return place < PACK_WEAPONS ? thing : (place - PACK_WEAPONS) * WEAPON_FORMS + thing;
}

/*
 * @routine C0:6481 RingWeaponNumber
 * WHAT IT DOES: The number of the weapon the party has of a kind.
 */
int RingWeaponNumber(int kind)
{
    return RingThingNumber(PACK_WEAPONS + kind);
}

/* Which entry a weapon has: those of the kinds before it that the party has are counted. */
static int count_weapons_before(int place)
{
    int count = 0;

    for (int before = PACK_WEAPONS; before < place; before++)
        if (g.pack[before].thing != PACK_FREE)
            count++;
    return count;
}

/*
 * @routine D0:D279 RingNoteWearer
 * WHAT IT DOES: Notes in the list who has a thing equipped, and opens the ring at it if it is the hero whose ring it is.
 * HOW: After an exchange the ring is open and stays as it is turned, so the entry is found from there.
 * Original: that way back goes round at the number of entries less one, which is right for the rings of armour, whose bin
 * does not turn, but one too few for the weapons. And a free place of the pack, which only RingListAgain asks about, looks
 * like the sprite child's.
 */
void RingNoteWearer(int place)
{
    bool weapon = ring.kind == RING_WEAPONS;
    int entry = weapon ? count_weapons_before(place) : place - RingGearPlaces(ring.kind).first_place;
    int wearer = g.pack[place].thing == PACK_FREE ? SPRITE_CHILD + 1 : g.pack[place].wearer;

    if (ring.gear_changed) {
        entry -= ring.turned;
        if (entry < 0)
            entry += ring.count - 1;
    } else if (wearer == ring.hero + 1) {
        ring.turned = entry;
    }
    ring.list[entry].wearer = (u8)wearer;
    ring.list[entry].refused = false;
    ring.list[entry].two_pictures = false;
}
