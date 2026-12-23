/* party.h: the three heroes together: their turn in a frame, and what holds for all of them. */
#ifndef SOM_PARTY_H
#define SOM_PARTY_H

#include "system/state.h"

void ObjectUpdateParty(void);                           /* the heroes' counters and followers, then ObjectUpdateOthers() */

/* The barrel (AILMENT_BARREL) is taken off every hero in play who can be given his look back. Also WeaponRestoreParty. */
void PartyChangeBack(Actor *hero);       /* takes the barrel off him, if nothing worse ails him */
void PartyChangeBackAll(void);
void PartyClearCharge(Actor *a);                        /* his charge and his next deed, and a hero's gauge at rest */

void PartyGaugeAtRest(Actor *a);                        /* only his gauge, unless his weapon still recharges */

/* All three stand still. False, and nothing done: an effect is on one of them. */
bool PartyHalt(void);

/* Whether a player can take this hero: he is in play and nobody leads him yet. The first asks too that nothing ails him
   that would keep him from acting, the second only that he is not dead. True: he is free (the original answers with the
   carry clear). */
bool PartyCanLeadAlone(const Actor *hero);
bool PartyCanLeadAiling(const Actor *hero);

#endif
