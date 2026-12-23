/* bag_add.c: putting a thing into the party's bags. */
#include "menu/bag_add.h"

#include "plus/plus.h"

static u8 *const refusal = &g.event_flags[FLAG_PACK_OR_MONEY_REFUSAL];

/* One of the rows of armour: the thing goes into its first free place. In a "New Game +" there is only ever one of each. */
static void add_armour(int thing, int wearer)
{
    int row = thing < 0x15 ? PACK_HELMETS : thing < 0x2A ? PACK_ARMOUR : PACK_ACCESSORIES;

    for (int i = 0; i < PACK_ROW_USED; i++) {
        PackPlace *place = &g.pack[row + i];
        if (place->thing == thing && plus(PLUS_UNIQUE_EQUIPMENT))
            break;
        if (place->thing == PACK_FREE) {
            *place = (PackPlace){ (u8)thing, (u8)wearer, 0 };
            *refusal = PACK_TOOK_IT;
            return;
        }
    }
    *refusal = PACK_NO_ROOM_FOR_ARMOUR;
}

/* An item that is there already is counted up; else it takes the first free place. */
static void add_item(int item)
{
    const int most = plus(PLUS_ITEM_LIMIT_INCREASE) ? 9 : plus(PLUS_SEVEN_ITEMS_MAX) ? 7 : 4;

    for (int i = 0; i < PACK_ITEM_PLACES; i++) {
        PackPlace *place = &g.pack[PACK_ITEMS + i];
        if (place->thing == PACK_FREE) {
            *place = (PackPlace){ (u8)item, 0, 1 };
            *refusal = PACK_TOOK_IT;
            return;
        }
        if (place->thing == item) {
            if (place->count >= most)
                break;
            place->count++;
            *refusal = PACK_TOOK_IT;
            return;
        }
    }
    *refusal = PACK_NO_ROOM_FOR_ITEM;
}

/*
 * @routine C0:6423 SaveBagAddMarkedDoor
 * @routine C0:64B3 SaveBagAddMarked
 * @routine C0:64C5 SaveBagAddNoted
 * @routine C0:64D1 SaveBagPlace
 * WHAT IT DOES: Puts a thing into the bags, for armour and weapons with who has it on.
 * HOW: The first number of each kind of armour stands for nothing, and like the numbers of no kind it is taken without
 * anything happening. A weapon takes the place of the one of its kind and stays with whoever holds that.
 */
void SaveBagAddMarked(int thing, int wearer)
{
    enum { ARMOUR_END = 0x3F, ITEM_KINDS = 12, WEAPON_LEVELS = 9, NO_ARMOUR = 0x15, NO_ACCESSORY = 0x2A };

    if (thing == GIVE_ARMOUR || thing == NO_ARMOUR || thing == NO_ACCESSORY) {
        *refusal = PACK_TOOK_IT;
    } else if (thing < ARMOUR_END) {
        add_armour(thing, wearer);
    } else if (thing >= GIVE_ITEM && thing < GIVE_ITEM + ITEM_KINDS) {
        add_item(thing - GIVE_ITEM);
    } else {
        *refusal = PACK_TOOK_IT;
        int weapon = thing - GIVE_WEAPON;
        if (weapon >= 0 && weapon < WEAPON_KINDS * WEAPON_LEVELS) {
            PackPlace *place = &g.pack[PACK_WEAPONS + weapon / WEAPON_LEVELS];
            place->wearer = place->thing == PACK_FREE ? (u8)wearer : (u8)(place->wearer | wearer);
            place->thing = (u8)(weapon % WEAPON_LEVELS);
        }
    }
}

/*
 * @routine C0:6420 SaveBagAddDoor
 * @routine C0:64BD SaveBagAdd
 * WHAT IT DOES: Puts a thing into the bags that nobody has on.
 */
void SaveBagAdd(int thing)
{
    SaveBagAddMarked(thing, 0);
}
