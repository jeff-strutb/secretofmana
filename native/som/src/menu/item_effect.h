/* item_effect.h: what a used item does to the one it is used on. */
#ifndef SOM_MENU_ITEM_EFFECT_H
#define SOM_MENU_ITEM_EFFECT_H

#include "system/state.h"

/* Works an item (0 to 12) on a hero, in both versions: also StatusItemUseOrChestOpen of the American one. */
void StatusItemUse(int item, Actor *on);

#endif
