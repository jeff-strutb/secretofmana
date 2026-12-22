/* spell_levels.h: the rules for a spell that is cast and for one that reaches its target. */
#ifndef SOM_SPELL_LEVELS_H
#define SOM_SPELL_LEVELS_H

#include "system/state.h"

/* He casts a->spell: a->spell_level is settled by his skill with a->spell_spirit, and its name is told. False: not
   enough magic points. They are taken when the first target is reached. Also StatusDoorPairHit; the target the original
   is given does nothing. */
bool MagicSpellCast(Actor *caster);

/* The spell does its work on the target, or the wall around the target throws it back at somebody of the other side, who
   is the result; else NULL. */
Actor *MagicSpellReach(Actor *caster, Actor *target);

#endif
