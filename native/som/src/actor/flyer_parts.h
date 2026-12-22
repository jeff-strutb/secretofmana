/* flyer_parts.h: what the three files of the flying boss (flyer_flight.c, flyer_attack.c, flyer_death.c) share. */
#ifndef SOM_FLYER_PARTS_H
#define SOM_FLYER_PARTS_H

#include "actor/flyer.h"

/* boss.state. It goes round: from entering to soaring away, the two attacks from afar, the fight, the flight across, and
   back to entering again. */
enum {
    FLYER_STARTS, FLYER_SOARS_AWAY, FLYER_TURNS_FAR, FLYER_STARTS_SPIN, FLYER_SPINS, FLYER_CHARGES, FLYER_SINKS_IN,
    FLYER_SWOOPS, FLYER_ENTERS, FLYER_FADES_OUT, FLYER_STARTS_CHARGE, FLYER_FIGHTS, FLYER_LEAVES, FLYER_RISES_IN,
    FLYER_LAND_PREPARES, FLYER_SWOOP_PREPARES, FLYER_SHRINKS_AWAY, FLYER_ENTERS_AGAIN, FLYER_DEATH_WAITS,
    FLYER_DEATH_BLASTS
};

/* flyer_attack.c */
void FlyerFight(Actor *a);

/* flyer_death.c: the states of its end; the first true when the boss is gone */
bool FlyerShrinkAway(Actor *a);
void FlyerDeathWait(Actor *a);
void FlyerDeathBlasts(Actor *a);
void FlyerPictureTurn(Actor *a);        /* g.turn from its size and its angle */

#endif
