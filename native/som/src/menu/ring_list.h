/* ring_list.h: what is on a ring: the list, the spells, the places of the gear, and what cannot be chosen. */
#ifndef SOM_MENU_RING_LIST_H
#define SOM_MENU_RING_LIST_H

#include "menu/ring.h"

void RingMakeList(void);                /* ring.list and ring.count for the ring that is set, turned to where it opens */
void RingClearMarks(void);              /* nobody's, not refused, one picture: for all places of the list */
void RingNoteWearer(int place);         /* who has the thing at a place of the pack goes into the list */
void RingMarkRefused(void);             /* marks the entries that cannot be chosen now */
void RingHideSprites(void);             /* all of the ring's sprites off the screen */

/* Where the things of a kind of ring are: weapons for RING_MAGIC and RING_SETTINGS, which have none. */
typedef struct RingGear {
    int first_place;                    /* in g.pack */
    int first_thing;                    /* the number of the kind's first thing: 0, 21 or 42 for armour */
} RingGear;
RingGear RingGearPlaces(RingKind kind);

/* The entries of the ring of settings, and the two among them that can be missing. */
enum { SETTINGS = 7, SETTING_ACTION_GRID = 4, SETTING_CONTROLLERS = 5 };
bool RingHasSetting(int setting);       /* as the ring was made */

/* The number of the thing at a place of the pack: a weapon's is WEAPON_FORMS times its kind and its form. */
int RingThingNumber(int place);
int RingWeaponNumber(int kind);         /* the same for the weapon the party has of a kind; it must have one */

/* The element at which the shown hero's ring of magic stands: 0 to 7, the girl's last being 7. */
int RingMagicElement(void);

/* The spell the open element was left at, a row of data.spells. The girl's three of an element stand behind the sprite
   child's; her element 7 is the second half of the row of his element 6. */
int RingChosenSpell(void);

/* A hero's menu: no armour in the pack. Selling: neither armour nor items. In the other menus never. */
bool RingAreBagsEmpty(void);

#endif
