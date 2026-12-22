/* bag_add.h: putting things into the party's bags. */
#ifndef SOM_MENU_BAG_ADD_H
#define SOM_MENU_BAG_ADD_H

#include "system/state.h"

/* How the game numbers a thing that is given, bought or found. Armour has the number it has in the bags; the first
   number of each kind of armour (0, $15, $2A) is no thing. */
enum {
    GIVE_ARMOUR = 0x00,                 /* to $3E: helmets, armour, accessories */
    GIVE_ITEM = 0x40,                   /* to $4B: the twelve items */
    GIVE_WEAPON = 0x80                  /* to $C7: nine levels for each of the eight kinds */
};

/* What it leaves in g.event_flags[FLAG_PACK_OR_MONEY_REFUSAL], where the event scripts look too. */
enum { PACK_TOOK_IT = 0, PACK_NO_ROOM_FOR_ARMOUR = 1, PACK_NO_ROOM_FOR_ITEM = 2 };

/* Puts a thing into the bags: armour and items where there is room, a weapon in place of the one of its kind. */
void SaveBagAdd(int thing);
/* The same with a wearer, 1 to 3. An item has none. */
void SaveBagAddMarked(int thing, int wearer);

#endif
