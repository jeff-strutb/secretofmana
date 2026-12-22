/* mana_magic.h: magic paid for, and magic that reaches its target (Secret of Mana; the Japanese version has other
   routines for both, in engine/spell_landing.h). */
#ifndef SOM_MENU_MANA_MAGIC_H
#define SOM_MENU_MANA_MAGIC_H

#include "system/state.h"

#if !JP
/* Whether the caster has the magic points for a spell. If so the message with its name is put in the queue; the points
   themselves are not taken here. */
bool StatusSpellCost(const Actor *caster, int spell);

/* What a spell sets going when it reaches its target, besides its own effect: the event of a target that waits for a
   spell, or the Mana Sword once both Mana Magic spells last. */
void StatusSpellLand(Actor *target, Actor *caster);
#endif

#endif
