/* ring_wait.h: the frames of a ring menu, and a ring's movement run to its end. */
#ifndef SOM_MENU_RING_WAIT_H
#define SOM_MENU_RING_WAIT_H

#include "menu/ring.h"

/* What a routine that goes on after a WAITING does first: the caption has its frame, and ring.pad is read. Where the
   original waits without reading the pad it is RingCaptionFrame() alone. Reading the pad can start the game again: after
   either of these ask flow_leaving(), and return WAITING if it says so. */
void RingFrame(void);
void RingReadPad(void);
void RingTakeEarlyPress(void);          /* before the buttons are looked at, with the ring at rest */

/* How a routine of a ring menu waits for the next frame: the sprites of this one are to be shown. A WAITING that comes
   from a routine below is only handed up. */
static inline Progress RingWait(void)
{
    g.blank_wanted |= WANT_SPRITES;
    return WAITING;
}

/* Frame after frame, one at least, until the player holds none of `buttons`; with `moves` the ring goes on meanwhile. */
Progress RingWaitButtonsUp(u16 buttons, bool moves);

void RingMake(void);                    /* builds the ring that is set and lets it grow from the middle */
void RingMakePlain(void);               /* the same, no longer as an element's spells */
Progress RingRunToRest(void);           /* until the ring stands still; the pad is not read */
Progress RingMakeAndSettle(void);

void RingRecallRing(void);              /* takes up the kind of ring the hero now shown had open last */
void RingClearResult(void);             /* the menu goes on, and nothing is chosen */

#endif
