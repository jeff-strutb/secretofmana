/* flyer.h: the flying boss drawn on the turning layer (flyer_flight.c, flyer_attack.c, flyer_death.c). */
#ifndef SOM_FLYER_H
#define SOM_FLYER_H

#include "system/state.h"

/* What the flying boss keeps for itself. A size is a number the picture is divided by, 0x100 for the size it was
   drawn in: the higher, the smaller it is shown. */
typedef struct __attribute__((may_alias)) FlyerOwn {
    s16 size;                   /* of the whole picture; while it vanishes, of its width */
    s16 size_down;              /* while it vanishes: of its height */
    u16 angle;                  /* how far the picture is turned, 1024 to a turn */
    u16 spin;                   /* while it vanishes: what the angle grows by each frame */
    s16 width_speed;            /* while it vanishes: how fast its width changes */
    s16 height_speed;           /* the same for its height */
    bool from_front;            /* the picture of the boss from the front is loaded, not the one from the side; the
                                   setup script asks for it when the fight comes back after another screen */
    bool width_grows;           /* while it vanishes: the second half, in which it is drawn thin */
    bool swoop_struck;          /* it has struck the characters on this flight across */
} FlyerOwn;
_Static_assert(sizeof(FlyerOwn) <= sizeof(((Boss *)0)->own), "FlyerOwn does not fit");
static inline FlyerOwn *flyer_own(Actor *a) { return (FlyerOwn *)&a->boss.own; }

bool FlyerUpdate(Actor *a);             /* state routine: one frame; true when the boss is gone */

#endif
