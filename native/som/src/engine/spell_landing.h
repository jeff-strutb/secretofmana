/* spell_landing.h: two rules for spells that the other version has in menu/mana_magic.h. */
#ifndef SOM_SPELL_LANDING_H
#define SOM_SPELL_LANDING_H

#include "system/state.h"

#if JP
bool StatusSpellAfford(const Actor *caster, int spell);         /* as StatusSpellCost */
void StatusSpellStrikes(Actor *target, Actor *caster);          /* as StatusSpellLand */
#endif

#endif
