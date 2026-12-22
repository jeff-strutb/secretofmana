/* record_setup.h: an actor's record filled for a fight, and what the party has when a new game begins. */
#ifndef SOM_MENU_RECORD_SETUP_H
#define SOM_MENU_RECORD_SETUP_H

#include "system/state.h"

/* With an enemy's numbers, data.enemies[number] and data.drops[number], and what follows from them, shields and chest_kind too. One of
   the three with MARK_SPECIAL gets SET_PERSON_FRAMES for its pictures. From 0x80 on, one who does not fight,
   with the number alone. */
void EnemySetUpRecord(Actor *a, u8 number);
void SaveNewGameBags(void);                     /* empty bags, the first money, ways to fight and the squares of the action grid */

#endif
