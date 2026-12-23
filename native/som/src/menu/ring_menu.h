/* ring_menu.h: the ring menus from opening to closing. */
#ifndef SOM_MENU_RING_MENU_H
#define SOM_MENU_RING_MENU_H

#include "system/flow.h"
#include "system/state.h"

/* ring.menu (menu/ring.h) */
typedef enum RingMenuKind { RING_MENU_CHARACTER, RING_MENU_BUY, RING_MENU_SELL, RING_MENU_FORGE } RingMenuKind;

/*
 * Each opens a ring menu and stays in it until it has closed; what was chosen is in g.menu_action and its companions.
 * `upper_palettes`: the ring may use sprite palettes 4 to 7, else 0 to 3; the half the field's sprites have left
 * (the original's number 0 means the upper ones, any other the lower).
 */
/* a character's own menu, opened by the pad of `opener`'s player; it does nothing for a dead one */
Progress RingOpenMember(bool upper_palettes, Actor *owner, Actor *opener);
Progress RingShopBuy(bool upper_palettes, Actor *keeper, int shop);
/* closes again at once when the party has nothing to sell */
Progress RingShopSell(bool upper_palettes, Actor *keeper);
Progress RingForge(bool upper_palettes, Actor *smith);

bool RingIsOpen(void);                  /* one stands on the screen and reads the pad */

/*
 * How the parts of a ring menu wait: after a WAITING the routine that goes on first calls RingFrame()
 * (menu/ring_wait.h), which gives the caption its frame and reads the pad, or RingCaptionFrame() (menu/ring_look.h)
 * alone where the original does not read the pad. Neither waits itself.
 *
 * A window menu opened from the ring of settings ends the ring menu at once: with it over, RingButtonsMember()
 * says RING_LEFT, and RingOpenMember ends its step and is DONE, with nothing closed or brought back.
 */

#endif
