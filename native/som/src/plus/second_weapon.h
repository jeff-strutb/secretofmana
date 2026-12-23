/* second_weapon.h: "New Game +": each hero has a second weapon chosen in the ring of weapons, and changes to it on a map without the menu.
   */
#ifndef SOM_PLUS_SECOND_WEAPON_H
#define SOM_PLUS_SECOND_WEAPON_H

#include "system/state.h"

enum { NO_SECOND = 0xFF };

u8 plus_second_weapon(const Actor *hero);       /* its kind, or NO_SECOND */
void plus_set_second_weapon(const Actor *hero, u8 kind);
void plus_forget_second_weapons(void);

void plus_swap_step(void);              /* each frame, before the buttons do anything else: changes for who has pressed for it */
bool plus_can_swap(const Actor *hero);  /* it would do something now */

#endif
