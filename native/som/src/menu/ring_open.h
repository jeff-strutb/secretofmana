/* ring_open.h: whose ring opens, and the ring built: its place, its entries and their sprites. */
#ifndef SOM_MENU_RING_OPEN_H
#define SOM_MENU_RING_OPEN_H

#include "menu/ring.h"

void RingStartGame(void);               /* a new game: every hero's menu opens at the weapons; for RingDoorInit too */

/* Sets the ring up for a hero's own menu, opened by the player of `opener`; when `shown` is another hero, one who is
   free is looked for. False when the one found is dead: no menu opens. */
bool RingFindMember(const Actor *shown, const Actor *opener);
bool RingNextMember(void);              /* goes on to the next hero whose menu may open; false if there is none */
bool RingMayGoTo(int hero);             /* his menu may open beside the one shown, or is the one it was opened with */
bool RingHasOtherKinds(void);           /* up and down lead from this ring to others */
/* Sets the ring up for a shop: the customer is the hero of the player who asked; when buying, the goods are those of
   g.shop_number. */
void ShopRingFindCustomer(void);

void RingRemember(void);                /* notes where the ring stands, so that it opens there again */
int RingSetting(void);                  /* which setting is at the top of their ring */
int RingEntryNumber(void);              /* the number in the list as it was made, before it was turned, of the entry at the top */

/* Both build at once, with the sound: the ring that is set, or the next one in the way of ring.step. One without
   entries is passed over. ring.blink and ring.picture_shift begin at 0 again. The icons go to the screen by
   RingSendIcons() and RingColors(). */
void RingOpenSame(void);
void RingOpenNext(void);

void RingSetMark(int place);            /* gives ring.entries[place] the mark of the hero who has it equipped */
int RingPalette(int number);            /* the sprite palette for a number, in the half that is not the icons' */
u16 RingMarkColours(int number);        /* the same as part of a Sprite.look, in front of all */

#endif
