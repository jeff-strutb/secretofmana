/* ring_exchange.h: weapons and armour on the ring: two picks change who has what, and what heroes may wear. */
#ifndef SOM_MENU_RING_EXCHANGE_H
#define SOM_MENU_RING_EXCHANGE_H

#include "menu/ring.h"

/* the second pick, on the ring of weapons and on those of armour */
Progress ExchangePressWeapon(void);
Progress ExchangeSecondPick(void);
void ExchangeRefuseAloud(void);         /* the sound, and nothing changes hands */

int RingPickEntry(void);                /* lets the entry at the top blink; whose it is: a hero, RING_NOBODYS, RING_THE_BIN */
void RingStopBlinking(void);
void RingHideMarks(void);               /* the three marks of the wearers off the screen */

/* Whether a hero may wear a piece of armour; on the ring of weapons, whether his weapon can be changed now. */
bool GearMayWear(int thing, int hero);
bool GearIsFixed(int thing);            /* it cannot be thrown away */
int GearReadWorn(const Actor *hero, RingKind kind);             /* the number of what he wears; for a weapon the real one */
void GearWriteWorn(Actor *hero, RingKind kind, int thing);
void GearWorkOutAgain(Actor *hero);     /* his values after a change, the charge he goes for cut to his skill */
/* outside of the menu: the party's weapon of this kind, which nobody has, in place of his own */
void GearTakeWeapon(Actor *hero, int kind);

/* After the menu: the icons of an exchange hop from one hero to the other, if there was one. */
Progress RingSwapFly(void);

#endif
